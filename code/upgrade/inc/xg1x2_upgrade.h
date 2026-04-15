/**
 * @file xg1x2_upgrade.h
 * @brief XG1X2 升级模块接口定义
 *
 * 分工说明：
 *   - 下载（do_download）      → 我们实现（SCP/TFTP 下载）
 *   - 验证（do_verify）        → 同事实现，我们提供调用接口
 *   - 执行（do_apply）         → 同事实现，我们提供调用接口
 *   - 重启（reboot）           → 我们实现（system reboot）
 *
 * CLI 命令示例：
 *   XG1X2# copy scp://user@192.168.5.50/ow-fw.bin fladisplay-fw.bin
 *   XG1X2# verify /sha256 fladisplay-fw.bin
 *   XG1X2# firmware apply fladisplay-fw.bin
 *   (升级成功后提示：Upgrade completed. Reboot now? [Y/N])
 *   XG1X2# reboot
 *
 */

#ifndef _XG1X2_UPGRADE_H_
#define _XG1X2_UPGRADE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================
 * 错误码定义
 * ============================================ */
#define XG_UPG_OK              0
#define XG_UPG_ERR            -1
#define XG_UPG_ERR_PARAM      -2
#define XG_UPG_ERR_DOWNLOAD   -3
#define XG_UPG_ERR_VERIFY     -4
#define XG_UPG_ERR_APPLY      -5
#define XG_UPG_ERR_ROLLBACK   -6
#define XG_UPG_ERR_BUSY       -7
#define XG_UPG_ERR_NO_PACKAGE -8
#define XG_UPG_ERR_AUTH       -9
#define XG_UPG_ERR_CANCELLED -10

/* ============================================
 * 升级包信息
 * ============================================ */
typedef struct {
    char        version[32];        /* 固件版本，如 "1.2.0" */
    char        build_date[32];     /* 构建日期，如 "2026-03-22" */
    char        size[32];          /* 包大小，如 "15.2 MB" */
    char        checksum[64];     /* 校验和（MD5 或 SHA256） */
    char        description[128];   /* 更新说明 */
    char        reserved[128];
} xg_upgrade_pkg_info_t;

/* ============================================
 * 升级状态
 * ============================================ */
typedef struct {
    int         state;             /* 当前状态，见 XG_UPG_STATE_* */
    int         progress;           /* 进度 0~100 */
    int         error_code;         /* 最近一次错误码 */
    char        current_partition[32];  /* 当前运行的分区名 */
    char        standby_partition[32]; /* 备用分区名 */
    char        last_error[128];    /* 错误描述 */
    uint64_t    last_upgrade_time;  /* 上次升级时间戳 */
    xg_upgrade_pkg_info_t pkg_info; /* 已下载包的信息 */
    char        reserved[256];
} xg_upgrade_status_t;

/* 升级状态值 */
#define XG_UPG_STATE_IDLE          0   /* 空闲，可执行升级 */
#define XG_UPG_STATE_DOWNLOADING    1   /* 正在下载 */
#define XG_UPG_STATE_VERIFYING      2   /* 正在验证 */
#define XG_UPG_STATE_APPLYING       3   /* 正在执行升级 */
#define XG_UPG_STATE_REBOOTING      4   /* 准备重启 */
#define XG_UPG_STATE_FAILED         5   /* 失败 */

/* ============================================
 * 下载协议类型
 * ============================================ */
typedef enum {
    XG_UPG_PROTO_TFTP  = 0,
    XG_UPG_PROTO_FTP   = 1,
    XG_UPG_PROTO_SCP   = 2,
    XG_UPG_PROTO_HTTP  = 3,
    XG_UPG_PROTO_HTTPS = 4,
} xg_upg_proto_t;

/* ============================================
 * 校验类型
 * ============================================ */
typedef enum {
    XG_UPG_HASH_NONE   = 0,
    XG_UPG_HASH_MD5    = 1,
    XG_UPG_HASH_SHA256 = 2,
} xg_upg_hash_type_t;

/* ============================================
 * 进度回调
 * @param percent  进度 0~100
 * ============================================ */
typedef void (*xg_upg_progress_cb)(int percent);

/* ============================================
 * 同事提供的回调（验证和执行由同事实现）
 * ============================================ */

/**
 * @brief 同事实现的验证回调
 * @param pkg_path   升级包路径（完整路径）
 * @param hash_type  校验类型（MD5 或 SHA256）
 * @param expected   期望的校验值（字符串）
 * @return XG_UPG_OK 成功，其他失败
 *
 * @note 由同事填写实现：
 *   - 调用 sha256sum / md5sum 校验文件
 *   - 读取包内元数据（version.txt / pkg.info）
 *   - 填充 xg_upgrade_pkg_info_t（通过 xg1x2_upgrade_set_pkg_info）
 */
typedef int (*xg_upg_verify_fn)(const char *pkg_path,
                                 xg_upg_hash_type_t hash_type,
                                 const char *expected);

/**
 * @brief 同事实现的升级执行回调
 * @param pkg_path   升级包路径（完整路径）
 * @return XG_UPG_OK 成功，其他失败
 *
 * @note 由同事填写实现：
 *   - 解压升级包到临时目录
 *   - 检查包内容
 *   - 格式化备用 rootfs 分区
 *   - 写入备用分区
 *   - 更新 UBoot 环境变量指向备用分区
 */
typedef int (*xg_upg_apply_fn)(const char *pkg_path);

/* ============================================
 * 注册同事实现的回调
 * ============================================ */

/**
 * @brief 注册验证回调（由同事调用，或在初始化时注册）
 */
void xg1x2_upgrade_set_verify_callback(xg_upg_verify_fn fn);

/**
 * @brief 注册执行升级回调（由同事调用，或在初始化时注册）
 */
void xg1x2_upgrade_set_apply_callback(xg_upg_apply_fn fn);

/**
 * @brief 同事在验证成功后调用，填充包信息
 */
void xg1x2_upgrade_set_pkg_info(const xg_upgrade_pkg_info_t *info);

/* ============================================
 * 下载接口（我们实现）
 * @param url       下载地址
 *                  tftp://<host>/<file>
 *                  scp://[user[:pass]@]<host>:/<path>/<file>
 * @param local_name 保存到本地的文件名（不含路径）
 * @param cb        进度回调（传 NULL 表示无回调）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_DOWNLOAD 失败
 * ============================================ */
int xg1x2_upgrade_download(const char *url, const char *local_name,
                           xg_upg_progress_cb cb);

/**
 * @brief 异步下载（在独立线程中执行，立即返回）
 * @param url        下载地址
 * @param local_name 保存文件名（NULL 使用 URL 中的文件名）
 * @note 此函数立即返回，实际下载在后台线程中进行
 */
void xg1x2_upgrade_download_async(const char *url, const char *local_name);

/* ============================================
 * 验证接口（调用同事的回调）
 * @param pkg_path   升级包路径（NULL 使用默认路径）
 * @param hash_type  校验类型（MD5 / SHA256）
 * @param expected   期望的校验值（字符串，NULL 表示跳过校验）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_VERIFY 失败
 * ============================================ */
int xg1x2_upgrade_verify(const char *pkg_path,
                         xg_upg_hash_type_t hash_type,
                         const char *expected);

/* ============================================
 * 执行升级接口（调用同事的回调）
 * @note 执行后 CLI 会提示 "Upgrade completed. Reboot now? [Y/N]"
 * @param pkg_path  升级包路径（NULL 使用默认路径）
 * @return XG_UPG_OK 成功，XG_UPG_ERR_APPLY 失败
 * ============================================ */
int xg1x2_upgrade_apply(const char *pkg_path);

/* ============================================
 * 查询状态接口
 * ============================================ */
int xg1x2_upgrade_status(xg_upgrade_status_t *status);

/* ============================================
 * 获取已下载包的信息
 * ============================================ */
int xg1x2_upgrade_get_pkg_info(xg_upgrade_pkg_info_t *info);

/* ============================================
 * 取消当前操作（仅 downloading 时有效）
 * ============================================ */
int xg1x2_upgrade_cancel(void);

/* ============================================
 * 获取错误描述
 * ============================================ */

/**
 * @brief 获取验证错误的文字描述（对应 do_verify() 正数错误码）
 * @param err_code do_verify() 返回的错误码（0=成功，1~11=错误）
 * @return 错误描述字符串
 */
const char* xg1x2_verify_strerror(int err_code);

/**
 * @brief 获取升级执行错误的文字描述（对应 do_apply() 正数错误码）
 * @param err_code do_apply() 返回的错误码（0=成功，1~4=错误）
 * @return 错误描述字符串
 */
const char* xg1x2_upgrade_strerror(int err_code);

/* ============================================
 * 模块初始化（core 启动时调用一次）
 * ============================================ */
int xg1x2_upgrade_init(void);

/* ============================================
 * 模块退出
 * ============================================ */
void xg1x2_upgrade_exit(void);

/* ============================================
 * 重启接口（我们实现，在 firmware apply 成功后调用）
 * ============================================ */
int xg1x2_upgrade_reboot(void);

#ifdef __cplusplus
}
#endif

#endif /* _XG1X2_UPGRADE_H_ */
