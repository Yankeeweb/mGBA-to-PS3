#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <sysmodule/sysmodule.h>
#include "frontend_rom_id.h"

#define LOG_FILE "/dev_hdd0/tmp/mgba_rom_inventory_v1.txt"
#define READ_BUFFER_SIZE 16384u
#define PATH_CAP 4096u

static FILE *report;
static unsigned rom_count;
static unsigned error_count;

static void csv_field(const char *value) {
    const unsigned char *p = (const unsigned char *)value;
    fputc('"', report);
    while (*p) {
        if (*p == '"') fputc('"', report);
        if (*p == '\n' || *p == '\r') {
            fputc(' ', report);
        } else {
            fputc(*p, report);
        }
        ++p;
    }
    fputc('"', report);
}

static int has_gba_extension(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot && strcasecmp(dot, ".gba") == 0;
}

static void inventory_rom(const char *path, const char *filename,
                          const char *device) {
    unsigned char buffer[READ_BUFFER_SIZE];
    unsigned char header_bytes[FRONTEND_GBA_HEADER_END];
    size_t header_used = 0;
    uint32_t crc = 0xFFFFFFFFu;
    uint64_t total = 0;
    int fd = open(path, O_RDONLY);
    int failed = 0;
    frontend_gba_header header;
    ssize_t got;

    if (fd < 0) {
        ++error_count;
        fprintf(report, "ERROR|OPEN|");
        csv_field(path);
        fprintf(report, "|errno=%d\n", errno);
        return;
    }

    while ((got = read(fd, buffer, sizeof(buffer))) > 0) {
        size_t amount = (size_t)got;
        if (header_used < sizeof(header_bytes)) {
            size_t copy = sizeof(header_bytes) - header_used;
            if (copy > amount) copy = amount;
            memcpy(header_bytes + header_used, buffer, copy);
            header_used += copy;
        }
        crc = frontend_crc32_update(crc, buffer, amount);
        total += amount;
    }
    if (got < 0) failed = 1;
    close(fd);

    if (failed) {
        ++error_count;
        fprintf(report, "ERROR|READ|");
        csv_field(path);
        fprintf(report, "|errno=%d\n", errno);
        return;
    }
    if (!frontend_gba_header_parse(header_bytes, header_used, &header)) {
        ++error_count;
        fprintf(report, "ERROR|SHORT_OR_INVALID_GBA_HEADER|");
        csv_field(path);
        fprintf(report, "|bytes=%llu\n", (unsigned long long)total);
        return;
    }

    fprintf(report, "ROM|%s|%llu|%08X|%s|%s|%s|%u|",
            device, (unsigned long long)total, crc ^ 0xFFFFFFFFu,
            header.game_code, header.maker_code, header.header_title,
            (unsigned)header.version);
    csv_field(filename);
    fputc('|', report);
    csv_field(path);
    fputc('\n', report);
    ++rom_count;
}

static void scan_directory(const char *directory, const char *device) {
    DIR *dir = opendir(directory);
    struct dirent *entry;
    if (!dir) {
        fprintf(report, "INFO|DIRECTORY_UNAVAILABLE|%s|errno=%d\n",
                directory, errno);
        return;
    }
    while ((entry = readdir(dir)) != NULL) {
        char full_path[PATH_CAP];
        struct stat st;
        int written;
        if (entry->d_name[0] == '.' || !has_gba_extension(entry->d_name))
            continue;
        written = snprintf(full_path, sizeof(full_path), "%s/%s",
                           directory, entry->d_name);
        if (written < 0 || (size_t)written >= sizeof(full_path)) {
            ++error_count;
            fprintf(report, "ERROR|PATH_TOO_LONG|");
            csv_field(entry->d_name);
            fputc('\n', report);
            continue;
        }
        if (stat(full_path, &st) != 0 || !S_ISREG(st.st_mode))
            continue;
        inventory_rom(full_path, entry->d_name, device);
    }
    closedir(dir);
}

int main(void) {
    unsigned port;
    char directory[64];
    int module_result = sysModuleLoad(SYSMODULE_FS);
    if (module_result != SYSMODULE_OK &&
        module_result != SYSMODULE_ERR_DUPLICATE) return 10;

    report = fopen(LOG_FILE, "w");
    if (!report) return 11;
    fprintf(report, "MGBA-PS3-ROM-INVENTORY-V1\n");
    fprintf(report, "FORMAT=ROM|device|size_bytes|crc32|game_code|maker_code|header_title|version|filename_csv|path_csv\n");
    fprintf(report, "NOTE=ROMs are opened read-only; paths and filenames are never changed.\n");

    scan_directory("/dev_hdd0/ROMS", "HDD");
    for (port = 0; port < 8; ++port) {
        (void)snprintf(directory, sizeof(directory),
                       "/dev_usb%03u/ROMS", port);
        (void)snprintf(directory + 0, sizeof(directory),
                       "/dev_usb%03u/ROMS", port);
        {
            char device[8];
            (void)snprintf(device, sizeof(device), "USB%03u", port);
            scan_directory(directory, device);
        }
    }

    fprintf(report, "SUMMARY|ROM_COUNT=%u|ERROR_COUNT=%u\n",
            rom_count, error_count);
    fclose(report);
    return 0;
}
