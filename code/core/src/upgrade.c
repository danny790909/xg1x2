#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include "../inc/upgrade.h"

#define KERNEL_IMG "/mnt/UDISK/u123/upgrade/kernel.img"
#define ROOTFS_IMG "/mnt/UDISK/u123/upgrade/rootfs.img"

/* 错误码定义：0=成功，正数=错误 */
#define DO_APPLY_OK                0
#define DO_APPLY_ERR_DD_FAILED     1
#define DO_APPLY_ERR_ENV_READ      2
#define DO_APPLY_ERR_ENV_WRITE     3
#define DO_APPLY_ERR_FILE_DELETE   4

/* ��ȡ U-Boot ���������������������ڻ��ȡʧ�ܷ��� -1 */
static int read_uboot_env(const char *name, int *value) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_printenv -n %s 2>/dev/null", name);
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        return -1;
    }
    char buf[16];
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        *value = atoi(buf);
        pclose(fp);
        return 0;
    }
    pclose(fp);
    return -1;
}

/* ���� U-Boot �������� */
static int write_uboot_env(const char *name, const char *value) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "fw_setenv %s %s", name, value);
    return system(cmd);
}

int do_apply() {
    struct stat st;
    int current;
    char cmd[256];
    char rfcmd[256]={0};
    char new_bootcmd[256]={0};  /* �㹻���Ŀ������ */
    int ret;
    int need_save_bcmd = 0;
    ulong boot_rootfs, boot_kernel;
    ulong upgrade_rootfs = 0;
    ulong upgrade_kernel = 0;
    if (read_uboot_env("boot_kernel", &current) != 0) {
            current = 0;
            boot_kernel = 0;
            printf("boot_kernel not set, default to 0\n");
        } else {
            printf("Current boot_kernel = %d\n", current);
            boot_kernel = current;
        }

    /* ���� kernel.img */
    if (stat(KERNEL_IMG, &st) == 0) {
    	need_save_bcmd = 1;
    	upgrade_kernel = 1;
        printf("kernel.img exists.\n");
        

        if (current == 0) {
        	boot_kernel = 1;
            printf("Writing kernel.img to mmcblk0p6\n");
            snprintf(cmd, sizeof(cmd), "dd if=%s of=/dev/mmcblk0p6 bs=4K seek=0 conv=fsync", KERNEL_IMG);
        } else {
        	boot_kernel = 0;
            printf("Writing kernel.img to mmcblk0p4\n");
            snprintf(cmd, sizeof(cmd), "dd if=%s of=/dev/mmcblk0p4 bs=4K seek=0 conv=fsync", KERNEL_IMG);
       }

        ret = system(cmd);
        if (ret != 0) {
            fprintf(stderr, "dd command failed for kernel.img (exit code %d)\n", ret);
            return DO_APPLY_ERR_DD_FAILED;
        }

        
    } else {
        printf("kernel.img does not exist, skipping.\n");
    }

    /* ���� rootfs.img */
    if (read_uboot_env("boot_rootfs", &current) != 0) {
            current = 0;
            boot_rootfs = 0;
            printf("boot_rootfs not set, default to 0\n");
        } else {
            printf("Current boot_rootfs = %d\n", current);
            boot_rootfs = current;
        }
    if (stat(ROOTFS_IMG, &st) == 0) {
    		need_save_bcmd = 1;
    		upgrade_rootfs = 1;
        printf("rootfs.img exists.\n");
        

        if (current == 0) {
        		boot_rootfs = 1;
            printf("Writing rootfs.img to mmcblk0p7\n");
            snprintf(cmd, sizeof(cmd), "dd if=%s of=/dev/mmcblk0p7 bs=4K seek=0 conv=fsync", ROOTFS_IMG);
            snprintf(rfcmd, sizeof(rfcmd), "resize2fs /dev/mmcblk0p7");
            
        } else  {
        	  boot_rootfs = 0;
            printf("Writing rootfs.img to mmcblk0p5\n");
            snprintf(cmd, sizeof(cmd), "dd if=%s of=/dev/mmcblk0p5 bs=4K seek=0 conv=fsync", ROOTFS_IMG);
            snprintf(rfcmd, sizeof(rfcmd), "resize2fs /dev/mmcblk0p5");
        } 

        ret = system(cmd);
        if (ret != 0) {
            fprintf(stderr, "dd command failed for rootfs.img (exit code %d)\n", ret);
            return DO_APPLY_ERR_DD_FAILED;
        }
				ret = system(rfcmd);
        if (ret != 0) {
            fprintf(stderr, "resize2fs command failed for rootfs.img (exit code %d)\n", ret);
            return DO_APPLY_ERR_DD_FAILED;
        }
        
    } else {
        printf("rootfs.img does not exist, skipping.\n");
    }
    if(need_save_bcmd)
    {
    	if(upgrade_kernel > 0)
    	{
    		int new_val = (boot_kernel == 0) ? 0 : 1;
        if (write_uboot_env("boot_kernel", new_val ? "1" : "0") != 0) {
            fprintf(stderr, "fw_setenv boot_kernel failed\n");
            return DO_APPLY_ERR_ENV_WRITE;
        }
        if (write_uboot_env("boot_kl_count", "1") != 0) {
            fprintf(stderr, "fw_setenv boot_kl_count failed\n");
            return DO_APPLY_ERR_ENV_WRITE;
        }
        printf("Set boot_kernel=%d, boot_kl_count=1\n", new_val);
    	}
    	if(upgrade_rootfs > 0)
    	{
    		int new_val = (boot_rootfs == 0) ? 0 : 1;
        if (write_uboot_env("boot_rootfs", new_val ? "1" : "0") != 0) {
            fprintf(stderr, "fw_setenv boot_rootfs failed\n");
            return DO_APPLY_ERR_ENV_WRITE;
        }
        if (write_uboot_env("boot_rf_count", "1") != 0) {
            fprintf(stderr, "fw_setenv boot_rf_count failed\n");
            return DO_APPLY_ERR_ENV_WRITE;
        }
        printf("Set boot_rootfs=%d, boot_rf_count=1\n", new_val);
    	}
    	/* ���ݵ�ǰ boot_rootfs �л� */
      if (boot_kernel == 0) {
          /* �л����ڶ��� rootfs */
          if(boot_rootfs == 0)
           {
            //strcpy(new_bootcmd, "run setargs_mmc boot_normal_2");
           	snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc boot_normal");
           }
           else
           {
           	//strcpy(new_bootcmd, "run setargs_mmc_2 boot_normal_2");
           	snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc_2 boot_normal");
           }
           
       } else {
           /* �л��ص�һ�� rootfs */
           if(boot_rootfs == 0)
           {
           	//strcpy(new_bootcmd, "run setargs_mmc boot_normal");
           	snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc boot_normal_2");
           }
           else
           {
           	//strcpy(new_bootcmd, "run setargs_mmc_2 boot_normal");
           	snprintf(new_bootcmd, sizeof(new_bootcmd), "run setargs_mmc_2 boot_normal_2");
           }
           
       }
       write_uboot_env("bootcmd", new_bootcmd);
    }

    /* ɾ�����������ļ� */
    if (remove(KERNEL_IMG) != 0 && errno != ENOENT) {
        perror("remove kernel.img");
        return DO_APPLY_ERR_FILE_DELETE;
    }
    if (remove(ROOTFS_IMG) != 0 && errno != ENOENT) {
        perror("remove rootfs.img");
        return DO_APPLY_ERR_FILE_DELETE;
    }
    printf("Deleted kernel.img and rootfs.img (if they existed).\n");

    return DO_APPLY_OK;
}
/*
int main() {
    printf("===== Starting do_apply() =====\n");
    int result = do_apply();
    if (result == DO_APPLY_OK) {
        printf("===== do_apply() succeeded =====\n");
    } else {
        printf("===== do_apply() failed with error code %d =====\n", result);
        switch (result) {
            case DO_APPLY_ERR_DD_FAILED:
                printf("Reason: dd command execution failed\n");
                break;
            case DO_APPLY_ERR_ENV_READ:
                printf("Reason: Failed to read U-Boot environment\n");
                break;
            case DO_APPLY_ERR_ENV_WRITE:
                printf("Reason: Failed to write U-Boot environment\n");
                break;
            case DO_APPLY_ERR_FILE_DELETE:
                printf("Reason: Failed to delete upgrade files\n");
                break;
            default:
                printf("Reason: Unknown error\n");
        }
    }
    return result;
}
*/