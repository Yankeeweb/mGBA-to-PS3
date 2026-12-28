#include <curl/curl.h>
#include <net/net.h>
#include <sysmodule/sysmodule.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "ca_bundle.h"

#define LOG_PATH "/dev_hdd0/tmp/mgba_artwork_curl_v2.txt"
#define IMAGE_PATH "/dev_hdd0/tmp/mgba_artwork_curl_v2.png"
#define PART_PATH "/dev_hdd0/tmp/mgba_artwork_curl_v2.png.part"
#define CA_PATH "/dev_hdd0/tmp/mgba_artwork_cacert_v2.pem"
#define IMAGE_URL "https://raw.githubusercontent.com/libretro-thumbnails/Nintendo_-_Game_Boy_Advance/a529df102e5d86724c112b0056cc9a81b60a2f58/Named_Titles/Pokemon%20-%20Emerald%20Version%20(USA%2C%20Europe).png"
#define EXPECTED_SIZE 7763u

static FILE *log_file, *image_file;
static uint64_t received_bytes;
static int net_module, net_ready;

static void log_line(const char *s) { if(log_file){fputs(s,log_file);fflush(log_file);} }
static void log_num(const char *key, uint64_t value) {
    char line[128]; snprintf(line,sizeof(line),"%s=%llu\n",key,(unsigned long long)value); log_line(line);
}
static int png_valid(const char *path, uint64_t *size_out) {
    static const unsigned char sig[8]={0x89,'P','N','G',13,10,26,10};
    unsigned char got[8]; FILE *fp=fopen(path,"rb"); long n; int ok=0;
    if(!fp)return 0;
    if(fseek(fp,0,SEEK_END)==0 && (n=ftell(fp))>=8 && fseek(fp,0,SEEK_SET)==0 &&
       fread(got,1,8,fp)==8 && !memcmp(got,sig,8)){ok=1;if(size_out)*size_out=(uint64_t)n;}
    fclose(fp);return ok;
}
static size_t write_callback(char *ptr,size_t size,size_t nmemb,void *userdata) {
    FILE *fp=(FILE*)userdata; size_t n=size*nmemb;
    if(!fp || fwrite(ptr,1,n,fp)!=n)return 0;
    received_bytes+=n;return n;
}
static int write_ca_bundle(void) {
    FILE *fp=fopen(CA_PATH,"wb"); size_t n;
    if(!fp){log_line("ERROR=CA_BUNDLE_OPEN\n");return 0;}
    n=fwrite(ca_bundle,1,ca_bundle_len,fp);
    if(n!=ca_bundle_len || fflush(fp)!=0){fclose(fp);log_line("ERROR=CA_BUNDLE_WRITE\n");return 0;}
    fclose(fp);log_num("CA_BUNDLE_BYTES",n);return 1;
}
static int network_init(void) {
    int ret=sysModuleLoad(SYSMODULE_NET);
    if(ret<0){log_num("ERROR_LOAD_NET",(uint32_t)ret);return 0;}net_module=1;
    ret=netInitialize();
    if(ret<0){log_num("ERROR_NET_INITIALIZE",(uint32_t)ret);return 0;}net_ready=1;
    log_line("STAGE=NET_STACK_READY\n");return 1;
}
static void network_shutdown(void) {
    if(net_ready){netDeinitialize();net_ready=0;}
    if(net_module){sysModuleUnload(SYSMODULE_NET);net_module=0;}
}
static int download_image(void) {
    CURL *curl=NULL; CURLcode cc; long status=0; double content_length=-1.0;
    int ok=0; uint64_t actual=0;
    if(!write_ca_bundle())return 0;
    image_file=fopen(PART_PATH,"wb");if(!image_file){log_line("ERROR=OPEN_TEMP_FILE\n");return 0;}
    received_bytes=0;curl=curl_easy_init();
    if(!curl){log_line("ERROR=CURL_EASY_INIT\n");goto done;}
    curl_easy_setopt(curl,CURLOPT_URL,IMAGE_URL);
    curl_easy_setopt(curl,CURLOPT_PROTOCOLS,CURLPROTO_HTTPS);
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(curl,CURLOPT_MAXREDIRS,5L);
    curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,25L);
    curl_easy_setopt(curl,CURLOPT_TIMEOUT,90L);
    curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(curl,CURLOPT_USERAGENT,"mGBA-PS3-Artwork-Curl-Test/2.0");
    curl_easy_setopt(curl,CURLOPT_SSLVERSION,CURL_SSLVERSION_TLSv1_2);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(curl,CURLOPT_CAINFO,CA_PATH);
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,write_callback);
    curl_easy_setopt(curl,CURLOPT_WRITEDATA,image_file);
    log_line("STAGE=CURL_TLS12_REQUEST\n");
    cc=curl_easy_perform(curl);
    log_num("CURL_RESULT",(uint32_t)cc);
    if(cc!=CURLE_OK){log_line("ERROR_CURL=");log_line(curl_easy_strerror(cc));log_line("\n");goto done;}
    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    curl_easy_getinfo(curl,CURLINFO_CONTENT_LENGTH_DOWNLOAD,&content_length);
    log_num("HTTP_STATUS",(uint32_t)status);
    if(content_length>=0.0)log_num("HTTP_CONTENT_LENGTH",(uint64_t)content_length);
    log_num("DOWNLOAD_BYTES",received_bytes);
    if(status!=200){log_line("ERROR=HTTP_STATUS_NOT_200\n");goto done;}
    if(content_length>=0.0 && (uint64_t)content_length!=EXPECTED_SIZE){log_line("ERROR=UNEXPECTED_CONTENT_LENGTH\n");goto done;}
    if(received_bytes!=EXPECTED_SIZE){log_line("ERROR=DOWNLOAD_SIZE_MISMATCH\n");goto done;}
    if(fflush(image_file)!=0){log_line("ERROR=FLUSH_TEMP_FILE\n");goto done;}
    fclose(image_file);image_file=NULL;
    if(!png_valid(PART_PATH,&actual)){log_line("ERROR=PNG_SIGNATURE_INVALID\n");goto done;}
    remove(IMAGE_PATH);
    if(rename(PART_PATH,IMAGE_PATH)!=0){log_line("ERROR=RENAME_CACHE_FILE\n");goto done;}
    log_num("SAVED_IMAGE_BYTES",actual);log_line("STAGE=IMAGE_SAVED\n");ok=1;
done:
    if(image_file){fclose(image_file);image_file=NULL;}
    if(!ok)remove(PART_PATH);
    if(curl)curl_easy_cleanup(curl);
    return ok;
}
int main(int argc,const char *argv[]) {
    uint64_t size=0;int ok=0;(void)argc;(void)argv;
    log_file=fopen(LOG_PATH,"wb");if(!log_file)return 2;
    log_line("MGBA-PS3-ARTWORK-CURL-TLS-CACHE-V2\nIMAGE=Pokemon Emerald title-screen thumbnail\n");
    if(png_valid(IMAGE_PATH,&size)&&size==EXPECTED_SIZE){
        log_line("STAGE=CACHE_HIT\n");log_num("CACHE_BYTES",size);log_line("RESULT=SUCCESS_CACHE_REUSED\n");ok=1;
    } else {
        log_line("STAGE=CACHE_MISS\n");
        if(network_init()){
            if(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK){
                log_line("STAGE=CURL_GLOBAL_READY\n");
                if(download_image()) { if(png_valid(IMAGE_PATH,&size)&&size==EXPECTED_SIZE){log_line("RESULT=SUCCESS_DOWNLOADED_AND_VERIFIED\n");ok=1;} }
                curl_global_cleanup();
            } else log_line("ERROR=CURL_GLOBAL_INIT\n");
        }
    }
    network_shutdown();log_line(ok?"STAGE=TEST_COMPLETE_OK\n":"STAGE=TEST_FAILED\n");
    fclose(log_file);log_file=NULL;return ok?0:1;
}
