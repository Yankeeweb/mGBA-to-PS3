#include <http/https.h>
#include <ssl/ssl.h>
#include <net/net.h>
#include <sysmodule/sysmodule.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define LOG_PATH "/dev_hdd0/tmp/mgba_artwork_net_test_v1.txt"
#define IMAGE_PATH "/dev_hdd0/tmp/mgba_artwork_net_v1.png"
#define PART_PATH "/dev_hdd0/tmp/mgba_artwork_net_v1.png.part"
#define IMAGE_URL "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/a529df102e5d86724c112b0056cc9a81b60a2f58/Named_Titles/Pokemon%20-%20Emerald%20Version%20(USA%2C%20Europe).png"
#define EXPECTED_SIZE 7763u
#define HTTP_POOL_SIZE 0x10000u
#define SSL_POOL_SIZE 0x40000u
#define RECEIVE_SIZE (16u * 1024u)

static FILE *log_file;
static void *http_pool, *ssl_pool, *cert_buffer;
static httpsData ca_list;
static int net_module, http_module, https_module, ssl_module;
static int net_ready, http_ready, ssl_ready, https_ready;

static void log_line(const char *s) {
    if (log_file) { fputs(s, log_file); fflush(log_file); }
}
static void log_u64(const char *key, uint64_t value) {
    char line[128];
    snprintf(line, sizeof(line), "%s=%llu\n", key, (unsigned long long)value);
    log_line(line);
}
static int png_valid(const char *path, uint64_t *size_out) {
    static const unsigned char sig[8]={0x89,'P','N','G',13,10,26,10};
    unsigned char got[8]; FILE *fp=fopen(path,"rb"); long n; int ok=0;
    if(!fp) return 0;
    if(fseek(fp,0,SEEK_END)==0 && (n=ftell(fp))>=8 &&
       fseek(fp,0,SEEK_SET)==0 && fread(got,1,8,fp)==8 && !memcmp(got,sig,8)) {
        ok=1; if(size_out) *size_out=(uint64_t)n;
    }
    fclose(fp); return ok;
}
static void net_shutdown(void) {
    if(https_ready){httpsEnd();https_ready=0;}
    if(ssl_ready){sslEnd();ssl_ready=0;}
    if(http_ready){httpEnd();http_ready=0;}
    if(net_ready){netDeinitialize();net_ready=0;}
    if(https_module){sysModuleUnload(SYSMODULE_HTTPS);https_module=0;}
    if(ssl_module){sysModuleUnload(SYSMODULE_SSL);ssl_module=0;}
    if(http_module){sysModuleUnload(SYSMODULE_HTTP);http_module=0;}
    if(net_module){sysModuleUnload(SYSMODULE_NET);net_module=0;}
    free(cert_buffer);cert_buffer=NULL; free(ssl_pool);ssl_pool=NULL; free(http_pool);http_pool=NULL;
}
static int net_initialize(void) {
    u32 cert_size=0; int ret;
    ret=sysModuleLoad(SYSMODULE_NET); if(ret<0){log_u64("ERROR_LOAD_NET",(uint32_t)ret);return 0;} net_module=1;
    ret=netInitialize(); if(ret<0){log_u64("ERROR_NET_INITIALIZE",(uint32_t)ret);return 0;} net_ready=1;
    log_line("STAGE=NET_STACK_READY\n");
    ret=sysModuleLoad(SYSMODULE_HTTP); if(ret<0){log_u64("ERROR_LOAD_HTTP",(uint32_t)ret);return 0;} http_module=1;
    http_pool=malloc(HTTP_POOL_SIZE); if(!http_pool){log_line("ERROR=HTTP_POOL_ALLOC\n");return 0;}
    ret=httpInit(http_pool,HTTP_POOL_SIZE); if(ret<0){log_u64("ERROR_HTTP_INIT",(uint32_t)ret);return 0;} http_ready=1;
    log_line("STAGE=HTTP_READY\n");
    ret=sysModuleLoad(SYSMODULE_HTTPS); if(ret<0){log_u64("ERROR_LOAD_HTTPS",(uint32_t)ret);return 0;} https_module=1;
    ret=sysModuleLoad(SYSMODULE_SSL); if(ret<0){log_u64("ERROR_LOAD_SSL",(uint32_t)ret);return 0;} ssl_module=1;
    ssl_pool=malloc(SSL_POOL_SIZE); if(!ssl_pool){log_line("ERROR=SSL_POOL_ALLOC\n");return 0;}
    ret=sslInit(ssl_pool,SSL_POOL_SIZE); if(ret<0){log_u64("ERROR_SSL_INIT",(uint32_t)ret);return 0;} ssl_ready=1;
    ret=sslCertificateLoader(SSL_LOAD_CERT_ALL,NULL,0,&cert_size);
    if(ret<0||!cert_size){log_u64("ERROR_CERT_SIZE",(uint32_t)ret);return 0;}
    cert_buffer=malloc(cert_size); if(!cert_buffer){log_line("ERROR=CERT_ALLOC\n");return 0;}
    ret=sslCertificateLoader(SSL_LOAD_CERT_ALL,cert_buffer,cert_size,NULL);
    if(ret<0){log_u64("ERROR_CERT_LOAD",(uint32_t)ret);return 0;}
    ca_list.ptr=cert_buffer; ca_list.size=cert_size;
    ret=httpsInit(1,&ca_list); if(ret<0){log_u64("ERROR_HTTPS_INIT",(uint32_t)ret);return 0;} https_ready=1;
    log_line("STAGE=HTTPS_READY\n"); log_u64("SYSTEM_CA_BYTES",cert_size); return 1;
}
static int download_image(void) {
    httpClientId client=0; httpTransId trans=0; httpUri uri; void *uri_pool=NULL;
    u32 uri_size=0, received=0; uint64_t content_length=0,total=0; int ret,status=0;
    FILE *fp=NULL; unsigned char buffer[RECEIVE_SIZE], sig[8];
    static const unsigned char png_sig[8]={0x89,'P','N','G',13,10,26,10};
    ret=httpCreateClient(&client); if(ret<0){log_u64("ERROR_HTTP_CREATE_CLIENT",(uint32_t)ret);goto fail;}
    httpClientSetConnTimeout(client,20000000); httpClientSetUserAgent(client,"mGBA-PS3-Artwork-Test/1.0"); httpClientSetAutoRedirect(client,1);
    ret=httpUtilParseUri(&uri,IMAGE_URL,NULL,0,&uri_size);
    if(ret<0||!uri_size){log_u64("ERROR_URI_SIZE",(uint32_t)ret);goto fail;}
    uri_pool=malloc(uri_size); if(!uri_pool){log_line("ERROR=URI_ALLOC\n");goto fail;}
    ret=httpUtilParseUri(&uri,IMAGE_URL,uri_pool,uri_size,0); if(ret<0){log_u64("ERROR_URI_PARSE",(uint32_t)ret);goto fail;}
    ret=httpCreateTransaction(&trans,client,HTTP_METHOD_GET,&uri); if(ret<0){log_u64("ERROR_HTTP_TRANSACTION",(uint32_t)ret);goto fail;}
    ret=httpSendRequest(trans,NULL,0,NULL); if(ret<0){log_u64("ERROR_HTTP_SEND",(uint32_t)ret);goto fail;}
    log_line("STAGE=HTTPS_REQUEST_SENT\n");
    ret=httpResponseGetStatusCode(trans,&status); if(ret<0){log_u64("ERROR_HTTP_STATUS_QUERY",(uint32_t)ret);goto fail;}
    log_u64("HTTP_STATUS",(uint32_t)status); if(status!=200){log_line("ERROR=HTTP_STATUS_NOT_200\n");goto fail;}
    ret=httpResponseGetContentLength(trans,&content_length); if(ret<0){log_u64("ERROR_CONTENT_LENGTH",(uint32_t)ret);goto fail;}
    log_u64("HTTP_CONTENT_LENGTH",content_length);
    if(content_length!=EXPECTED_SIZE){log_line("ERROR=UNEXPECTED_CONTENT_LENGTH\n");goto fail;}
    remove(PART_PATH); fp=fopen(PART_PATH,"wb"); if(!fp){log_line("ERROR=OPEN_TEMP_FILE\n");goto fail;}
    do {
        received=0; ret=httpRecvResponse(trans,buffer,sizeof(buffer),&received);
        if(ret>0){log_u64("ERROR_HTTP_RECEIVE",(uint32_t)ret);goto fail;}
        if(received){size_t n=fwrite(buffer,1,received,fp);if(n!=received){log_line("ERROR=SHORT_FILE_WRITE\n");goto fail;}total+=n;}
    } while(received!=0);
    if(fflush(fp)!=0){log_line("ERROR=FLUSH_TEMP_FILE\n");goto fail;} fclose(fp);fp=NULL;
    log_u64("DOWNLOAD_BYTES",total); if(total!=EXPECTED_SIZE){log_line("ERROR=DOWNLOAD_SIZE_MISMATCH\n");goto fail;}
    fp=fopen(PART_PATH,"rb"); if(!fp){log_line("ERROR=REOPEN_TEMP_FILE\n");goto fail;}
    if(fread(sig,1,8,fp)!=8||memcmp(sig,png_sig,8)){fclose(fp);fp=NULL;log_line("ERROR=PNG_SIGNATURE_INVALID\n");goto fail;}
    fclose(fp);fp=NULL; remove(IMAGE_PATH);
    if(rename(PART_PATH,IMAGE_PATH)!=0){log_line("ERROR=RENAME_CACHE_FILE\n");goto fail;}
    log_line("STAGE=IMAGE_SAVED\n");
    httpDestroyTransaction(trans);httpDestroyClient(client);free(uri_pool);return 1;
fail:
    if(fp)fclose(fp);remove(PART_PATH);if(trans)httpDestroyTransaction(trans);if(client)httpDestroyClient(client);free(uri_pool);return 0;
}
int main(int argc,const char *argv[]) {
    uint64_t size=0; int ok=0; (void)argc;(void)argv;
    log_file=fopen(LOG_PATH,"wb");if(!log_file)return 2;
    log_line("MGBA-PS3-ARTWORK-HTTPS-CACHE-V1\nIMAGE=Pokemon Emerald title-screen thumbnail\nSOURCE=Libretro Thumbnails, pinned tree revision\n");
    if(png_valid(IMAGE_PATH,&size)&&size==EXPECTED_SIZE){
        log_line("STAGE=CACHE_HIT\n");log_u64("CACHE_BYTES",size);log_line("RESULT=SUCCESS_CACHE_REUSED\n");ok=1;
    } else {
        log_line("STAGE=CACHE_MISS\n");
        if(net_initialize()&&download_image()){
            if(png_valid(IMAGE_PATH,&size)&&size==EXPECTED_SIZE){log_u64("SAVED_IMAGE_BYTES",size);log_line("RESULT=SUCCESS_DOWNLOADED_AND_VERIFIED\n");ok=1;}
            else log_line("ERROR=FINAL_CACHE_VALIDATION_FAILED\n");
        }
    }
    net_shutdown();log_line(ok?"STAGE=TEST_COMPLETE_OK\n":"STAGE=TEST_FAILED\n");fclose(log_file);log_file=NULL;return ok?0:1;
}
