/**
 * @file lx_upgrade.c
 * @brief 同事实现的升级执行模块（A/B 双分区 dd 写入）
 *
 * 负责：
 *   - 读取 unpacker 解包出来的 kernel.img 和 rootfs.img
 *   - 通过 dd 写入对方分区（mmcblk0p4~7）
 *   - resize2fs 扩展 rootfs 分区
 *   - 设置 UBoot 环境变量：boot_kernel / boot_rootfs / boot_*_count
 *   - 切换 bootcmd 到对方分区
 *
 * 分区布局（固定）：
 *   boot_kernel=0: kernel 备用=/dev/mmcblk0p6  rootfs 备用=/dev/mmcblk0p7
 *   boot_kernel=1: kernel 备用=/dev/mmcblk0p4  rootfs 备用=/dev/mmcblk0p5
 *
 * 作为 xg1x2_upgrade 的 apply 回调使用：
 *   g_apply_fn = lx_do_apply;
 *   // 调用前确保 lx_do_unpack_and_verify() 已成功执行
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>

/* ============================================
 * 路径配置（与 lx_unpacker.c 保持一致）
 * ============================================ */
#ifndef XG_UPG_TMP_DIR
#define XG_UPG_TMP_DIR  "/mnt/UDISK/xg1x2/upgrade/tmp"
#endif

#define KERNEL_IMG   XG_UPG_TMP_DIR "/kernel.img"
#define ROOTFS_IMG   XG_UPG_TMP_DIR "/rootfs.img"

/* 错误码 */
#define ERR_DD_FAILED          -1
#define ERR_ENV_READ_FAILED    -2
#define ERR_ENV_WRITE_FAILED   -3
#define ERR_FILE_DELETE_FAILED -4

/* ============================================
 * 错误码转 xg_upgrade 错误码
 * ============================================ */
static int err_to_xg(int code)
{
    if (code == 0) return 0;  /* XG_UPG_OK */
    return -5;               /* XG_UPG_ERR_APPLY */
}

/* ============================================
 * 内部辅助函数
 * ============================================ */

/* 读取 UBoot 环境变量（整数），失败返回 -1 */
static int read_uboot_env_int(const char *name)
{
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_printenv -n %s 2>/dev/null", name);
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    char buf[32];
    int val = -1;
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        val = atoi(buf);
    }
    pclose(fp);
    return val;
}

/* 写入 UBoot 环境变量 */
static int write_uboot_env(const char *name, const char *value)
{
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s 2>&1", name, value);
    int ret = system(cmd);
    if (ret != 0) {
        fprintf(stderr, "[LX-Apply] fw_setenv %s %s failed (ret=%d)\n",
                name, value, ret);
    }
    return ret;
}

/* ============================================
 * 升级执行主函数（作为 apply 回调）
 *
 * 流程：
 * 1. 读取当前 boot_kernel / boot_rootfs
 * 2. 写入 kernel.img 到对方 kernel 分区
 * 3. 写入 rootfs.img 到对方 rootfs 分区 + resize2fs
 * 4. 设置 boot_kernel / boot_rootfs / boot_*_count 环境变量
 * 5. 切换 bootcmd 到对方分区
 * 6. 删除 img 文件（不留升级痕迹）
 * ============================================ */
int lx_do_apply(const char *pkg_path)
{
    (void)pkg_path;  /* 路径已由 unpacker 处理，本函数从固定位置读 img */

    struct stat st;
    int ret;
    ulong boot_kernel = 0, boot_rootfs = 0;
    int upgrade_kernel = 0, upgrade_rootfs = 0;
    int need_save_bcmd = 0;

    printf("[LX-Apply] ===== Starting do_apply() =====\n");

    /* 读取当前 boot_kernel */
    int current_kernel = read_uboot_env_int("boot_kernel");
    if (current_kernel < 0) {
        current_kernel = 0;
        printf("[LX-Apply] boot_kernel not set, default to 0\n");
    } else {
        printf("[LX-Apply] Current boot_kernel = %d\n", current_kernel);
    }
    boot_kernel = (ulong)current_kernel;

    /* 写入 kernel.img */
    if (stat(KERNEL_IMG, &st) == 0) {
        need_save_bcmd = 1;
        upgrade_kernel = 1;

        char dd_cmd[256];
        if (current_kernel == 0) {
            boot_kernel = 1;
            printf("[LX-Apply] Writing kernel.img to /dev/mmcblk0p6\n");
            snprintf(dd_cmd, sizeof(dd_cmd),
                     "dd if=%s of=/dev/mmcblk0p6 bs=4K seek=0 conv=fsync 2>&1",
                     KERNEL_IMG);
        } else {
            boot_kernel = 0;
            printf("[LX-Apply] Writing kernel.img to /dev/mmcblk0p4\n");
            snprintf(dd_cmd, sizeof(dd_cmd),
                     "dd if=%s of=/dev/mmcblk0p4 bs=4K seek=0 conv=fsync 2>&1",
                     KERNEL_IMG);
        }

        printf("[LX-Apply] CMD: %s\n", dd_cmd);
        ret = system(dd_cmd);
        if (ret != 0) {
            fprintf(stderr, "[LX-Apply] dd failed for kernel.img (exit %d)\n", ret);
            return err_to_xg(ERR_DD_FAILED);
        }
        printf("[LX-Apply] kernel.img written OK\n");
    } else {
        printf("[LX-Apply] kernel.img not found, skipping kernel write\n");
    }

    /* 读取当前 boot_rootfs */
    int current_rootfs = read_uboot_env_int("boot_rootfs");
    if (current_rootfs < 0) {
        current_rootfs = 0;
        printf("[LX-Apply] boot_rootfs not set, default to 0\n");
    } else {
        printf("[LX-Apply] Current boot_rootfs = %d\n", current_rootfs);
    }
    boot_rootfs = (ulong)current_rootfs;

    /* 写入 rootfs.img */
    if (stat(ROOTFS_IMG, &st) == 0) {
        need_save_bcmd = 1;
        upgrade_rootfs = 1;

        char dd_cmd[256];
        char rs_cmd[256];
        if (current_rootfs == 0) {
            boot_rootfs = 1;
            printf("[LX-Apply] Writing rootfs.img to /dev/mmcblk0p7\n");
            snprintf(dd_cmd, sizeof(dd_cmd),
                     "dd if=%s of=/dev/mmcblk0p7 bs=4K seek=0 conv=fsync 2>&1",
                     ROOTFS_IMG);
            snprintf(rs_cmd, sizeof(rs_cmd),
                     "resize2fs /dev/mmcblk0p7 2>&1");
        } else {
            boot_rootfs = 0;
            printf("[LX-Apply] Writing rootfs.img to /dev/mmcblk0p5\n");
            snprintf(dd_cmd, sizeof(dd_cmd),
                     "dd if=%s of=/dev/mmcblk0p5 bs=4K seek=0 conv=fsync 2>&1",
                     ROOTFS_IMG);
            snprintf(rs_cmd, sizeof(rs_cmd),
                     "resize2fs /dev/mmcblk0p5 2>&1");
        }

        printf("[LX-Apply] CMD: %s\n", dd_cmd);
        ret = system(dd_cmd);
        if (ret != 0) {
            fprintf(stderr, "[LX-Apply] dd failed for rootfs.img (exit %d)\n", ret);
            return err_to_xg(ERR_DD_FAILED);
        }
        printf("[LX-Apply] rootfs.img written OK\n");

        printf("[LX-Apply] CMD: %s\n", rs_cmd);
        ret = system(rs_cmd);
        if (ret != 0) {
            fprintf(stderr, "[LX-Apply] resize2fs warning (exit %d), continuing...\n", ret);
        } else {
            printf("[LX-Apply] resize2fs OK\n");
        }
    } else {
        printf("[LX-Apply] rootfs.img not found, skipping rootfs write\n");
    }

    /* 更新 UBoot 环境变量 */
    if (need_save_bcmd) {
        if (upgrade_kernel) {
            int new_kernel = (boot_kernel == 0) ? 1 : 0;
            char val_str[8];
            snprintf(val_str, sizeof(val_str), "%d", new_kernel);
            if (write_uboot_env("boot_kernel", val_str) != 0)
                return err_to_xg(ERR_ENV_WRITE_FAILED);
            if (write_uboot_env("boot_kl_count", "1") != 0)
                return err_to_xg(ERR_ENV_WRITE_FAILED);
            printf("[LX-Apply] Set boot_kernel=%d, boot_kl_count=1\n", new_kernel);
        }

        if (upgrade_rootfs) {
            int new_rootfs = (boot_rootfs == 0) ? 1 : 0;
            char val_str[8];
            snprintf(val_str, sizeof(val_str), "%d", new_rootfs);
            if (write_uboot_env("boot_rootfs", val_str) != 0)
                return err_to_xg(ERR_ENV_WRITE_FAILED);
            if (write_uboot_env("boot_rf_count", "1") != 0)
                return err_to_xg(ERR_ENV_WRITE_FAILED);
            printf("[LX-Apply] Set boot_rootfs=%d, boot_rf_count=1\n", new_rootfs);
        }

        /* 切换 bootcmd 到对方分区 */
        /* boot_kernel=0: 切换到"另一个" rootfs
         * boot_kernel=1: 切换回"原来的" rootfs */
        char new_bootcmd[256] = {0};
        if (boot_kernel == 0) {
            /* 切换到对方 rootfs */
            if (boot_rootfs == 0) {
                snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc boot_normal");
            } else {
                snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc_2 boot_normal");
            }
        } else {
            /* 切换回原来的 rootfs */
            if (boot_rootfs == 0) {
                snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc boot_normal_2");
            } else {
                snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc_2 boot_normal_2");
            }
        }
        printf("[LX-Apply] Switching bootcmd to: %s\n", new_bootcmd);
        if (write_uboot_env("bootcmd", new_bootcmd) != 0)
            return err_to_xg(ERR_ENV_WRITE_FAILED);
    }

    /* 删除 img 文件（不留升级痕迹） */
    if (remove(KERNEL_IMG) != 0 && errno != ENOENT) {
        fprintf(stderr, "[LX-Apply] remove kernel.img failed: %s\n", strerror(errno));
        return err_to_xg(ERR_FILE_DELETE_FAILED);
    }
    if (remove(ROOTFS_IMG) != 0 && errno != ENOENT) {
        fprintf(stderr, "[LX-Apply] remove rootfs.img failed: %s\n", strerror(errno));
        return err_to_xg(ERR_FILE_DELETE_FAILED);
    }
    printf("[LX-Apply] Deleted kernel.img and rootfs.img (if existed)\n");

    printf("[LX-Apply] ===== do_apply() succeeded =====\n");
    return err_to_xg(0);
}
