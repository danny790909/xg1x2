/**
 * @file lx_unpacker.c
 * @brief 同事实现的升级包解包+验证模块
 *
 * 负责：
 *   - 读取 .pack 格式升级包（4字节头 + info文本 + tar.gz数据）
 *   - 校验整个包的 MD5
 *   - tar.gz 解压到 INSTALL_DIR
 *   - 逐文件校验 size + MD5
 *
 * 依赖：md5sum, tar, statvfs（标准工具）
 *
 * 使用方式（作为 xg1x2_upgrade 的 verify 回调）：
 *   g_verify_fn = lx_do_unpack_and_verify;
 *   // 内部自动设置 g_extracted_dir 全局路径
 *   g_apply_fn  = lx_do_apply;  // 读取 g_extracted_dir 下的 img 文件
 */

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

/* 引入 xg_upg_hash_type_t 枚举定义（与 xg1x2_upgrade.h 保持一致）*/
#include "../inc/xg1x2_upgrade.h"

/* ============================================
 * 路径配置（统一到 XG_UPG_TMP_DIR）
 * ============================================ */
#ifndef XG_UPG_TMP_DIR
#define XG_UPG_TMP_DIR  "/mnt/UDISK/xg1x2/upgrade/tmp"
#endif

#define MAX_PATH        1024
#define MD5_STR_LEN     32

#define INSTALL_DIR      XG_UPG_TMP_DIR

/* 错误码（与 xg1x2_upgrade.h 保持一致） */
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

/* 错误码转 xg_upgrade 错误码 */
static int err_to_xg(int code)
{
    switch (code) {
        case DO_VERIFY_OK:             return 0;  /* XG_UPG_OK */
        case DO_VERIFY_ERR_ARGS:       return -2; /* XG_UPG_ERR_PARAM */
        case DO_VERIFY_ERR_OPEN_MERGED:
        case DO_VERIFY_ERR_READ_INFO_LEN:
        case DO_VERIFY_ERR_CREATE_INFO_TMP:
        case DO_VERIFY_ERR_INFO_INCOMPLETE:
        case DO_VERIFY_ERR_CREATE_PKG_TMP:
        case DO_VERIFY_ERR_PARSE_INFO: return -4; /* XG_UPG_ERR_VERIFY */
        case DO_VERIFY_ERR_MD5_MISMATCH: return -4;
        case DO_VERIFY_ERR_DISK_SPACE:  return -5; /* XG_UPG_ERR_APPLY */
        case DO_VERIFY_ERR_TAR_EXTRACT: return -5;
        case DO_VERIFY_ERR_VERIFY_FILES: return -4;
        default: return -1;
    }
}

/* ============================================
 * 全局：解包输出目录（do_unpack 写，do_apply 读）
 * ============================================ */
static char g_extracted_dir[MAX_PATH] = {0};
const char* lx_unpacker_get_extracted_dir(void)
{
    return g_extracted_dir;
}

/* ============================================
 * 辅助函数
 * ============================================ */
static void get_md5(const char *filepath, char *md5_str)
{
    char cmd[MAX_PATH + 20];
    snprintf(cmd, sizeof(cmd), "md5sum \"%s\" 2>/dev/null", filepath);
    FILE *fp = popen(cmd, "r");
    if (!fp) {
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

static int32_t read_int32(FILE *fp)
{
    int32_t net;
    if (fread(&net, sizeof(net), 1, fp) != 1)
        return -1;
    return ntohl(net);
}

typedef struct {
    char path[MAX_PATH];
    long long size;
    char md5[MD5_STR_LEN + 1];
} FileInfo;

static int parse_info_file(const char *infopath, char *version, long long *total_size,
                          int *file_count, char *package_md5, FileInfo **files)
{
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
                    fclose(fp);
                    free(file_list);
                    return -1;
                }
                file_list = new_list;
            }

            char *p = line + 5;
            while (*p == ' ') p++;
            char *space = strchr(p, ' ');
            if (!space) continue;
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
        free(file_list);
        return -1;
    }

    *total_size = tsize;
    *file_count = file_idx;
    *files = file_list;
    return 0;
}

static int check_disk_space(const char *dir, long long needed)
{
    struct statvfs vfs;
    if (statvfs(dir, &vfs) != 0)
        return 0;
    unsigned long long free_space = (unsigned long long)vfs.f_frsize * vfs.f_bavail;
    return free_space >= (unsigned long long)needed;
}

static int verify_files(FileInfo *files, int count, const char *base_dir)
{
    int ok = 1;
    for (int i = 0; i < count; i++) {
        char fullpath[2048];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", base_dir, files[i].path);

        struct stat st;
        if (stat(fullpath, &st) != 0) {
            fprintf(stderr, "[LX-Unpack] File missing: %s\n", fullpath);
            ok = 0;
            continue;
        }
        if (st.st_size != files[i].size) {
            fprintf(stderr, "[LX-Unpack] Size mismatch %s: expected %lld, got %lld\n",
                    files[i].path, files[i].size, (long long)st.st_size);
            ok = 0;
        }
        char md5[MD5_STR_LEN + 1];
        get_md5(fullpath, md5);
        if (strcmp(md5, files[i].md5) != 0) {
            fprintf(stderr, "[LX-Unpack] MD5 mismatch %s: expected %s, got %s\n",
                    files[i].path, files[i].md5, md5);
            ok = 0;
        }
    }
    return ok;
}

/* ============================================
 * 解包+验证主函数（作为 verify 回调）
 *
 * .pack 格式：
 *   [4字节: info区长度(网络序)] [info区(文本)] [tar.gz数据]
 *
 * info 区格式（纯文本，换行分隔）：
 *   version: <版本>
 *   total_size: <总大小>
 *   file_count: <文件数>
 *   package_md5: <整包MD5>
 *   file: <相对路径> <大小> <MD5>
 *   ...
 * ============================================ */
int lx_do_unpack_and_verify(const char *filepath,
                            int hash_type,
                            const char *expected)
{
    (void)hash_type;
    (void)expected;
    /* hash_type / expected 由调用方管理，本模块自验证 */

    FILE *merged_fp = NULL;
    FILE *info_tmp = NULL;
    FILE *pkg_tmp = NULL;
    int ret_code = DO_VERIFY_OK;
    FileInfo *files = NULL;
    char version[64] = "";
    long long total_size = 0;
    int file_count = 0;
    char package_md5[MD5_STR_LEN + 1] = "";

    /* 记录输出目录 */
    snprintf(g_extracted_dir, sizeof(g_extracted_dir), "%s", INSTALL_DIR);

    if (!filepath) {
        ret_code = DO_VERIFY_ERR_ARGS;
        goto cleanup;
    }

    /* 创建安装目录 */
    char mkdir_cmd[MAX_PATH];
    snprintf(mkdir_cmd, sizeof(mkdir_cmd), "mkdir -p \"%s\" 2>/dev/null", INSTALL_DIR);
    system(mkdir_cmd);

    /* 打开 .pack 文件 */
    merged_fp = fopen(filepath, "rb");
    if (!merged_fp) {
        fprintf(stderr, "[LX-Unpack] Cannot open: %s\n", filepath);
        ret_code = DO_VERIFY_ERR_OPEN_MERGED;
        goto cleanup;
    }

    /* 读取 info 区长度 */
    int32_t info_len = read_int32(merged_fp);
    if (info_len <= 0) {
        fprintf(stderr, "[LX-Unpack] Invalid info length: %d\n", info_len);
        ret_code = DO_VERIFY_ERR_READ_INFO_LEN;
        goto cleanup;
    }

    /* 提取 info 区到临时文件 */
    char info_tmp_path[MAX_PATH];
    char pkg_tmp_path[MAX_PATH];
    snprintf(info_tmp_path, sizeof(info_tmp_path), "%s/info.tmp", INSTALL_DIR);
    snprintf(pkg_tmp_path, sizeof(pkg_tmp_path), "%s/package.tmp", INSTALL_DIR);

    info_tmp = fopen(info_tmp_path, "wb");
    if (!info_tmp) {
        ret_code = DO_VERIFY_ERR_CREATE_INFO_TMP;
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
        ret_code = DO_VERIFY_ERR_INFO_INCOMPLETE;
        goto cleanup;
    }

    /* 提取 tar.gz 数据到临时文件 */
    pkg_tmp = fopen(pkg_tmp_path, "wb");
    if (!pkg_tmp) {
        ret_code = DO_VERIFY_ERR_CREATE_PKG_TMP;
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

    /* 解析 info 文件 */
    if (parse_info_file(info_tmp_path, version, &total_size, &file_count,
                        package_md5, &files) != 0) {
        fprintf(stderr, "[LX-Unpack] Failed to parse info file\n");
        ret_code = DO_VERIFY_ERR_PARSE_INFO;
        goto cleanup;
    }
    printf("[LX-Unpack] Package version: %s, file_count: %d\n", version, file_count);

    /* 校验整包 MD5 */
    char calc_md5[MD5_STR_LEN + 1];
    get_md5(pkg_tmp_path, calc_md5);
    if (strcmp(calc_md5, package_md5) != 0) {
        fprintf(stderr, "[LX-Unpack] Package MD5 mismatch! expected: %s, got: %s\n",
                package_md5, calc_md5);
        ret_code = DO_VERIFY_ERR_MD5_MISMATCH;
        goto cleanup;
    }
    printf("[LX-Unpack] Package MD5 verified OK\n");

    /* 检查磁盘空间 */
    if (!check_disk_space(INSTALL_DIR, total_size)) {
        fprintf(stderr, "[LX-Unpack] Insufficient disk space in %s, need %lld bytes\n",
                INSTALL_DIR, total_size);
        ret_code = DO_VERIFY_ERR_DISK_SPACE;
        goto cleanup;
    }
    printf("[LX-Unpack] Disk space sufficient\n");

    /* tar.gz 解压到 INSTALL_DIR */
    char tar_cmd[2048];
    snprintf(tar_cmd, sizeof(tar_cmd),
             "tar --warning=no-timestamp --no-same-owner -xzf \"%s\" -C \"%s\" 2>&1",
             pkg_tmp_path, INSTALL_DIR);
    printf("[LX-Unpack] Extracting: %s\n", tar_cmd);
    int sys_ret = system(tar_cmd);
    if (sys_ret != 0) {
        fprintf(stderr, "[LX-Unpack] tar extraction failed (ret=%d)\n", sys_ret);
        ret_code = DO_VERIFY_ERR_TAR_EXTRACT;
        goto cleanup;
    }
    printf("[LX-Unpack] tar extraction completed\n");

    /* 逐文件校验 */
    printf("[LX-Unpack] Verifying extracted files (size + MD5)...\n");
    if (!verify_files(files, file_count, INSTALL_DIR)) {
        fprintf(stderr, "[LX-Unpack] File verification failed\n");
        ret_code = DO_VERIFY_ERR_VERIFY_FILES;
        goto cleanup;
    }
    printf("[LX-Unpack] All files verified successfully\n");
    ret_code = DO_VERIFY_OK;

cleanup:
    if (merged_fp) fclose(merged_fp);
    if (info_tmp) fclose(info_tmp);
    if (pkg_tmp) fclose(pkg_tmp);
    unlink(info_tmp_path);
    unlink(pkg_tmp_path);
    if (files) free(files);

    if (ret_code != DO_VERIFY_OK) {
        fprintf(stderr, "[LX-Unpack] do_unpack failed with code %d\n", ret_code);
    } else {
        printf("[LX-Unpack] do_unpack OK. Extracted to: %s\n", INSTALL_DIR);
    }

    return err_to_xg(ret_code);
}
