#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/statvfs.h>
#include <fcntl.h>
#include <errno.h>
#include <arpa/inet.h>
#include <stdint.h>
#include <stdarg.h>

#include "../inc/upgrade.h"

#define MAX_PATH 1024
#define MD5_STR_LEN 32

// 固定安装目录，请根据实际需要修改
#define INSTALL_DIR "/mnt/UDISK/u123"

#define DO_VERIFY_OK               0
#define DO_VERIFY_ERR_ARGS         1
#define DO_VERIFY_ERR_OPEN_MERGED  2
#define DO_VERIFY_ERR_READ_INFO_LEN 3
#define DO_VERIFY_ERR_CREATE_INFO_TMP 4
#define DO_VERIFY_ERR_INFO_INCOMPLETE 5
#define DO_VERIFY_ERR_CREATE_PKG_TMP  6
#define DO_VERIFY_ERR_PARSE_INFO      7
#define DO_VERIFY_ERR_MD5_MISMATCH    8
#define DO_VERIFY_ERR_DISK_SPACE      9
#define DO_VERIFY_ERR_TAR_EXTRACT    10
#define DO_VERIFY_ERR_VERIFY_FILES   11

typedef struct {
    char path[MAX_PATH];
    long long size;
    char md5[MD5_STR_LEN + 1];
} FileInfo;

void get_md5(const char *filepath, char *md5_str);
int32_t read_int32(FILE *fp);
int parse_info_file(const char *infopath, char *version, long long *total_size,
                    int *file_count, char *package_md5, FileInfo **files);
int check_disk_space(const char *dir, long long needed);
int verify_files(FileInfo *files, int count, const char *base_dir);

int do_verify(const char *filepath) {
    FILE *merged_fp = NULL;
    FILE *info_tmp = NULL;
    FILE *pkg_tmp = NULL;
    int ret = DO_VERIFY_OK;
    FileInfo *files = NULL;
    char version[64] = "";
    long long total_size = 0;
    int file_count = 0;
    char package_md5[MD5_STR_LEN + 1] = "";

    if (!filepath) {
        ret = DO_VERIFY_ERR_ARGS;
        goto cleanup;
    }

    // 创建安装目录（如果不存在）
    char mkdir_cmd[MAX_PATH];
    snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir -p \"%s\"", INSTALL_DIR);
    if (system(mkdir_cmd) != 0) {
        fprintf(stderr, "Failed to create installation directory: %s\n", INSTALL_DIR);
        ret = DO_VERIFY_ERR_DISK_SPACE;
        goto cleanup;
    }

    merged_fp = fopen(filepath, "rb");
    if (!merged_fp) {
        perror("fopen merged file");
        ret = DO_VERIFY_ERR_OPEN_MERGED;
        goto cleanup;
    }

    int32_t info_len = read_int32(merged_fp);
    if (info_len <= 0) {
        fprintf(stderr, "Invalid info length\n");
        ret = DO_VERIFY_ERR_READ_INFO_LEN;
        goto cleanup;
    }

    // 构建临时文件完整路径
    char info_tmp_path[MAX_PATH];
    char pkg_tmp_path[MAX_PATH];
    snprintf(info_tmp_path, sizeof(info_tmp_path), "%s/info.tmp", INSTALL_DIR);
    snprintf(pkg_tmp_path, sizeof(pkg_tmp_path), "%s/package.tmp", INSTALL_DIR);

    info_tmp = fopen(info_tmp_path, "wb");
    if (!info_tmp) {
        perror("fopen info.tmp");
        ret = DO_VERIFY_ERR_CREATE_INFO_TMP;
        goto cleanup;
    }

    char buf[4096];
    size_t remaining = info_len;
    while (remaining > 0) {
        size_t to_read = (remaining < sizeof(buf)) ? remaining : sizeof(buf);
        size_t n = fread(buf, 1, to_read, merged_fp);
        if (n == 0) break;
        fwrite(buf, 1, n, info_tmp);
        remaining -= n;
    }
    fclose(info_tmp);
    info_tmp = NULL;

    if (remaining != 0) {
        fprintf(stderr, "Failed to read full info data\n");
        ret = DO_VERIFY_ERR_INFO_INCOMPLETE;
        goto cleanup;
    }

    pkg_tmp = fopen(pkg_tmp_path, "wb");
    if (!pkg_tmp) {
        perror("fopen package.tmp");
        ret = DO_VERIFY_ERR_CREATE_PKG_TMP;
        goto cleanup;
    }

    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), merged_fp)) > 0) {
        fwrite(buf, 1, n, pkg_tmp);
    }
    fclose(pkg_tmp);
    pkg_tmp = NULL;
    fclose(merged_fp);
    merged_fp = NULL;

    // 删除原始合并文件
    unlink(filepath);

    // 解析 info 文件（使用完整路径）
    if (parse_info_file(info_tmp_path, version, &total_size, &file_count, package_md5, &files) != 0) {
        fprintf(stderr, "Failed to parse info file\n");
        ret = DO_VERIFY_ERR_PARSE_INFO;
        goto cleanup;
    }

    char calc_md5[MD5_STR_LEN + 1];
    get_md5(pkg_tmp_path, calc_md5);
    if (strcmp(calc_md5, package_md5) != 0) {
        fprintf(stderr, "Package MD5 mismatch! Expected: %s, got: %s\n", package_md5, calc_md5);
        ret = DO_VERIFY_ERR_MD5_MISMATCH;
        goto cleanup;
    }
    printf("Package MD5 verified.\n");

    // 检查安装目录磁盘空间
    if (!check_disk_space(INSTALL_DIR, total_size)) {
        fprintf(stderr, "Insufficient disk space in %s. Need %lld bytes.\n", INSTALL_DIR, total_size);
        ret = DO_VERIFY_ERR_DISK_SPACE;
        goto cleanup;
    }
    printf("Disk space sufficient.\n");

    // 解压到固定目录
    char tar_cmd[MAX_PATH];
    snprintf(tar_cmd, sizeof(tar_cmd),
             "tar --warning=no-timestamp --no-same-owner -xzf \"%s\" -C \"%s\"",
             pkg_tmp_path, INSTALL_DIR);
    printf("Executing: %s\n", tar_cmd);
    int sys_ret = system(tar_cmd);
    if (sys_ret != 0) {
        fprintf(stderr, "tar extraction failed\n");
        ret = DO_VERIFY_ERR_TAR_EXTRACT;
        goto cleanup;
    }

    printf("Verifying extracted files (size and MD5 only)...\n");
    int verify_ok = verify_files(files, file_count, INSTALL_DIR);
    if (!verify_ok) {
        fprintf(stderr, "File verification failed.\n");
        ret = DO_VERIFY_ERR_VERIFY_FILES;
        goto cleanup;
    }

    printf("All files verified successfully.\n");
    ret = DO_VERIFY_OK;

cleanup:
    if (merged_fp) fclose(merged_fp);
    if (info_tmp) fclose(info_tmp);
    if (pkg_tmp) fclose(pkg_tmp);
    // 删除临时文件（使用完整路径）
    unlink(info_tmp_path);
    unlink(pkg_tmp_path);
    if (files) free(files);
    return ret;
}

/*
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <merged_file.pack>\n", argv[0]);
        return DO_VERIFY_ERR_ARGS;
    }

    int ret = do_verify(argv[1]);
    switch (ret) {
        case DO_VERIFY_OK:
            printf("Verification and extraction completed successfully.\n");
            break;
        case DO_VERIFY_ERR_ARGS:
            fprintf(stderr, "Error: Invalid arguments.\n");
            break;
        case DO_VERIFY_ERR_OPEN_MERGED:
            fprintf(stderr, "Error: Cannot open merged file.\n");
            break;
        case DO_VERIFY_ERR_READ_INFO_LEN:
            fprintf(stderr, "Error: Failed to read info length.\n");
            break;
        case DO_VERIFY_ERR_CREATE_INFO_TMP:
            fprintf(stderr, "Error: Cannot create temporary info file.\n");
            break;
        case DO_VERIFY_ERR_INFO_INCOMPLETE:
            fprintf(stderr, "Error: Incomplete info data in merged file.\n");
            break;
        case DO_VERIFY_ERR_CREATE_PKG_TMP:
            fprintf(stderr, "Error: Cannot create temporary package file.\n");
            break;
        case DO_VERIFY_ERR_PARSE_INFO:
            fprintf(stderr, "Error: Failed to parse info file.\n");
            break;
        case DO_VERIFY_ERR_MD5_MISMATCH:
            fprintf(stderr, "Error: Package MD5 mismatch.\n");
            break;
        case DO_VERIFY_ERR_DISK_SPACE:
            fprintf(stderr, "Error: Insufficient disk space or directory creation failed.\n");
            break;
        case DO_VERIFY_ERR_TAR_EXTRACT:
            fprintf(stderr, "Error: tar extraction failed.\n");
            break;
        case DO_VERIFY_ERR_VERIFY_FILES:
            fprintf(stderr, "Error: File verification failed after extraction.\n");
            break;
        default:
            fprintf(stderr, "Error: Unknown error code %d.\n", ret);
            break;
    }
    return ret;
}
*/
void get_md5(const char *filepath, char *md5_str) {
    char cmd[MAX_PATH + 20];
    snprintf(cmd, sizeof(cmd), "md5sum \"%s\"", filepath);
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        perror("popen md5sum");
        strcpy(md5_str, "error");
        return;
    }
    char line[128];
    if (fgets(line, sizeof(line), fp))
        sscanf(line, "%32s", md5_str);
    else
        strcpy(md5_str, "error");
    pclose(fp);
}

int32_t read_int32(FILE *fp) {
    int32_t net;
    if (fread(&net, sizeof(net), 1, fp) != 1)
        return -1;
    return ntohl(net);
}

int parse_info_file(const char *infopath, char *version, long long *total_size,
                    int *file_count, char *package_md5, FileInfo **files) {
    FILE *fp = fopen(infopath, "r");
    if (!fp) return -1;

    char line[4096];
    FileInfo *file_list = NULL;
    int file_capacity = 0;
    int file_idx = 0;
    long long tsize = 0;
    int fcount = 0;

    while (fgets(line, sizeof(line), fp)) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';

        if (strncmp(line, "version:", 8) == 0) {
            strcpy(version, line + 8);
        } else if (strncmp(line, "total_size:", 11) == 0) {
            tsize = atoll(line + 11);
        } else if (strncmp(line, "file_count:", 11) == 0) {
            fcount = atoi(line + 11);
        } else if (strncmp(line, "package_md5:", 12) == 0) {
            strcpy(package_md5, line + 12);
        } else if (strncmp(line, "file:", 5) == 0) {
            if (file_idx >= file_capacity) {
                file_capacity = file_capacity ? file_capacity * 2 : 10;
                FileInfo *new_list = realloc(file_list, file_capacity * sizeof(FileInfo));
                if (!new_list) {
                    perror("realloc");
                    fclose(fp);
                    free(file_list);
                    return -1;
                }
                file_list = new_list;
            }

            char *p = line + 5;
            while (*p == ' ') p++;
            char *space = strchr(p, ' ');
            if (!space) {
                fprintf(stderr, "Invalid file line: %s\n", line);
                continue;
            }
            int len = space - p;
            if (len >= MAX_PATH) len = MAX_PATH - 1;
            strncpy(file_list[file_idx].path, p, len);
            file_list[file_idx].path[len] = '\0';

            char *next;
            file_list[file_idx].size = strtoll(space + 1, &next, 10);
            while (*next == ' ') next++;
            strncpy(file_list[file_idx].md5, next, MD5_STR_LEN);
            file_list[file_idx].md5[MD5_STR_LEN] = '\0';

            file_idx++;
        }
    }
    fclose(fp);

    if (fcount > 0 && file_idx != fcount) {
        fprintf(stderr, "File count mismatch: expected %d, got %d\n", fcount, file_idx);
        free(file_list);
        return -1;
    }

    *total_size = tsize;
    *file_count = file_idx;
    *files = file_list;
    return 0;
}

int check_disk_space(const char *dir, long long needed) {
    struct statvfs vfs;
    if (statvfs(dir, &vfs) != 0) {
        perror("statvfs");
        return 0;
    }
    unsigned long long free_space = (unsigned long long)vfs.f_frsize * vfs.f_bavail;
    return free_space >= (unsigned long long)needed;
}

int verify_files(FileInfo *files, int count, const char *base_dir) {
    int ok = 1;
    for (int i = 0; i < count; i++) {
        char fullpath[MAX_PATH];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", base_dir, files[i].path);

        struct stat st;
        if (stat(fullpath, &st) != 0) {
            fprintf(stderr, "File missing: %s\n", fullpath);
            ok = 0;
            continue;
        }

        if (st.st_size != files[i].size) {
            fprintf(stderr, "Size mismatch for %s: expected %lld, got %lld\n",
                    files[i].path, files[i].size, (long long)st.st_size);
            ok = 0;
        }

        char md5[MD5_STR_LEN + 1];
        get_md5(fullpath, md5);
        if (strcmp(md5, files[i].md5) != 0) {
            fprintf(stderr, "MD5 mismatch for %s: expected %s, got %s\n",
                    files[i].path, files[i].md5, md5);
            ok = 0;
        }
    }
    return ok;
}