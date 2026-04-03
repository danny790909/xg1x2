/**
 * @file xg1x2_snmp.c
 * @brief XG1X2 SNMP Sub-Agent - 基于 net-snmp 5.8 AgentX 协议
 *
 * 架构:
 *   NMS --> snmpd(主代理:161) --AgentX--> 本程序 --UDS--> xg1x2_core
 *
 * snmpd.conf 需要配置:
 *   master agentx
 *
 * 编译 (x86 本地):
 *   NETSNMP_PREFIX=/usr/local/xg1x2-snmp make ARCH=x86 -C snmp
 *
 * 编译 (ARM 交叉):
 *   NETSNMP_PREFIX=/usr/local/xg1x2-snmp make ARCH=arm CROSS_PREFIX=arm-linux-gnueabihf- -C snmp
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>

/* net-snmp: MUST include config first */
#include <net-snmp/net-snmp-config.h>
#include <net-snmp/net-snmp-includes.h>
#include <net-snmp/agent/net-snmp-agent-includes.h>
#include <net-snmp/agent/snmpd.h>   /* SUB_AGENT, MASTER_AGENT */
#include <net-snmp/agent/mib_modules.h>  /* init_mib_modules */

#include "../core/inc/xg1x2_common.h"
#include "../lib/xg1x2_uds.h"

/*==============================================
 * OID 定义（与 XG1X2-MIB.mib 对应）
 * 1.3.6.1.4.1.60401.1.100.{group}.{item}
 *==============================================*/

#define OID_LEN  12  /* 基础 OID 长度 */

static oid oid_device_status[]   = { 1,3,6,1,4,1,60401,1,100,1,1,1 };
static oid oid_switch_port[]      = { 1,3,6,1,4,1,60401,1,100,1,1,2 };
static oid oid_switch_count[]     = { 1,3,6,1,4,1,60401,1,100,1,1,3 };
static oid oid_device_model[]     = { 1,3,6,1,4,1,60401,1,100,1,1,4 };
static oid oid_device_serial[]    = { 1,3,6,1,4,1,60401,1,100,1,1,5 };
static oid oid_sw_version[]       = { 1,3,6,1,4,1,60401,1,100,1,1,6 };
static oid oid_uptime[]           = { 1,3,6,1,4,1,60401,1,100,1,1,7 };

/*==============================================
 * 设备状态缓存
 *==============================================*/
static struct {
    int         current_port;
    int         switch_count;
    char        model[32];
    char        serial[32];
    char        sw_version[16];
    float       cpu_usage;
    float       mem_total;
    float       mem_free;
    int         power_status;
    uint64_t   uptime;
    time_t      last_refresh;
} g_dev = {
    .current_port = 1,
    .model = "",
    .serial = "XG1X2-DEFAULT-001",
    .sw_version = XG1X2_VERSION_STR,
};

/*==============================================
 * UDS 通信：查询/控制 xg1x2_core
 *==============================================*/

static void update_dev_state(void)
{
    /* 每秒最多刷新一次 */
    if (time(NULL) - g_dev.last_refresh < 1) return;

    xg_uds_client_t *c = xg_uds_client_create(XG1X2_CORE_SOCK);
    if (!c) return;

    if (xg_uds_client_connect(c) != XG_OK) {
        xg_uds_client_destroy(c);
        return;
    }

    uint8_t buf[256];
    uint32_t len;

    /* 获取光路状态 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_SWITCH_GET, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= 4) g_dev.current_port = (int)buf[0];
    }

    /* 获取系统状态 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_SYS_STATUS, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= sizeof(xg_sys_status_t)) {
            xg_sys_status_t *s = (xg_sys_status_t*)buf;
            g_dev.cpu_usage  = s->cpu_usage;
            g_dev.mem_total  = s->mem_total;
            g_dev.mem_free   = s->mem_free;
            g_dev.power_status = s->power_status;
            g_dev.uptime     = s->uptime;
        }
    }

    /* 获取设备信息 */
    len = sizeof(buf);
    if (xg_uds_client_call(c, XG_CMD_DEV_INFO, NULL, 0, buf, &len, 3000) == XG_OK) {
        if (len >= sizeof(xg_device_info_t)) {
            xg_device_info_t *i = (xg_device_info_t*)buf;
            if (i->model[0])     strncpy(g_dev.model, i->model, sizeof(g_dev.model)-1);
            if (i->serial[0])   strncpy(g_dev.serial, i->serial, sizeof(g_dev.serial)-1);
            if (i->sw_version[0]) strncpy(g_dev.sw_version, i->sw_version, sizeof(g_dev.sw_version)-1);
        }
    }

    xg_uds_client_destroy(c);
    g_dev.last_refresh = time(NULL);
}

static int do_switch_set(int port)
{
    if (port != 1 && port != 2) return -1;

    xg_uds_client_t *c = xg_uds_client_create(XG1X2_CORE_SOCK);
    if (!c) return -1;

    int ret = -1;
    if (xg_uds_client_connect(c) == XG_OK) {
        uint8_t p = (uint8_t)port;
        uint8_t rbuf[64];
        uint32_t rlen = sizeof(rbuf);
        if (xg_uds_client_call(c, XG_CMD_SWITCH_SET, &p, 1, rbuf, &rlen, 3000) == XG_OK) {
            g_dev.current_port = port;
            g_dev.switch_count++;
            ret = 0;
        }
    }
    xg_uds_client_destroy(c);
    return ret;
}

/*==============================================
 * 辅助宏
 *==============================================*/

#define GET_VAL(o)  (reqinfo->mode == MODE_GET || reqinfo->mode == MODE_GETNEXT)
#define SET_VAL(o)  (reqinfo->mode == MODE_SET_ACTION)

/*==============================================
 * SNMP Handler: xg1x2DeviceStatus (RO)
 * 1=OK, 2=WARNING, 3=ERROR
 *==============================================*/
static int handle_device_status(netsnmp_mib_handler *h,
                               netsnmp_handler_registration *reg,
                               netsnmp_agent_request_info *reqinfo,
                               netsnmp_request_info *requests)
{
    (void)h; (void)reg;
    static int val = 1;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        val = (g_dev.power_status == 1) ? 1 : 3;
        snmp_set_var_typed_value(requests->requestvb, ASN_INTEGER, &val, sizeof(val));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_switch_port, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2SwitchPort (RW)
 *==============================================*/
static int handle_switch_port(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_INTEGER,
            &g_dev.current_port, sizeof(g_dev.current_port));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_switch_count, OID_LEN);
        }
        return SNMP_ERR_NOERROR;
    }

    if (reqinfo->mode == MODE_SET_RESERVE1) {
        if (requests->requestvb->type != ASN_INTEGER) {
            return SNMP_ERR_WRONGTYPE;
        }
        return SNMP_ERR_NOERROR;
    }

    if (reqinfo->mode == MODE_SET_ACTION) {
        int port = *(requests->requestvb->val.integer);
        if (port != 1 && port != 2) return SNMP_ERR_WRONGVALUE;
        if (do_switch_set(port) != 0) return SNMP_ERR_GENERR;
        return SNMP_ERR_NOERROR;
    }

    return SNMP_ERR_NOSUCHNAME;
}

/*==============================================
 * SNMP Handler: xg1x2SwitchCount (RO)
 *==============================================*/
static int handle_switch_count(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_COUNTER,
            &g_dev.switch_count, sizeof(g_dev.switch_count));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_device_model, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2DeviceModel (RO)
 *==============================================*/
static int handle_device_model(netsnmp_mib_handler *h,
                              netsnmp_handler_registration *reg,
                              netsnmp_agent_request_info *reqinfo,
                              netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.model, strlen(g_dev.model));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_device_serial, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2DeviceSerial (RO)
 *==============================================*/
static int handle_device_serial(netsnmp_mib_handler *h,
                               netsnmp_handler_registration *reg,
                               netsnmp_agent_request_info *reqinfo,
                               netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.serial, strlen(g_dev.serial));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_sw_version, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2SoftwareVersion (RO)
 *==============================================*/
static int handle_sw_version(netsnmp_mib_handler *h,
                            netsnmp_handler_registration *reg,
                            netsnmp_agent_request_info *reqinfo,
                            netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        snmp_set_var_typed_value(requests->requestvb, ASN_OCTET_STR,
            g_dev.sw_version, strlen(g_dev.sw_version));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_uptime, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * SNMP Handler: xg1x2Uptime (RO, timeticks)
 *==============================================*/
static int handle_uptime(netsnmp_mib_handler *h,
                         netsnmp_handler_registration *reg,
                         netsnmp_agent_request_info *reqinfo,
                         netsnmp_request_info *requests)
{
    (void)h; (void)reg;

    if (GET_VAL(reqinfo)) {
        update_dev_state();
        uint32_t ticks = (uint32_t)(g_dev.uptime * 100);
        snmp_set_var_typed_value(requests->requestvb, ASN_TIMETICKS, &ticks, sizeof(ticks));
        if (reqinfo->mode == MODE_GETNEXT) {
            snmp_set_var_objid(requests->requestvb, oid_uptime, OID_LEN);
        }
    }
    return SNMP_ERR_NOERROR;
}

/*==============================================
 * 信号处理
 *==============================================*/
static volatile int g_running = 1;
static void sig_handler(int sig)
{
    (void)sig;
    g_running = 0;
}

/*==============================================
 * 主函数
 *==============================================*/

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;

    printf("===========================================\n");
    printf("  XG1X2 SNMP Sub-Agent (AgentX)\n");
    printf("  Version: %s\n", XG1X2_VERSION_STR);
    printf("  Net-SNMP: 5.8\n");
    printf("===========================================\n\n");

    /* 信号 */
    signal(SIGTERM, sig_handler);
    signal(SIGINT,  sig_handler);

    /* 禁止 net-snmp 自动加载标准 MIB 模块
     * 子代理只提供自定义 OID，不需要系统 MIB */
    setenv("MIBS", "", 1);

    /* 关键：设置 Agent 角色为 SUB_AGENT
     * 这样 init_agent() 会在内部提前返回，不初始化主代理模块 */
    netsnmp_ds_set_boolean(NETSNMP_DS_APPLICATION_ID,
                            NETSNMP_DS_AGENT_ROLE, SUB_AGENT);
    printf("[SNMP] Agent role: SUB_AGENT\n");

    /* 网络初始化 */
    SOCK_STARTUP;

    /* 初始化 Agent（注册配置处理）
     * 由于已设置 SUB_AGENT 角色，init_agent 会在
     * USING_AGENTX_SUBAGENT_MODULE 分支提前 return */
    printf("[SNMP] init_agent(\"xg1x2_snmp\")...\n");
    init_agent("xg1x2_snmp");
    printf("[SNMP] init_agent done.\n");

    /* 注册 MIB handlers（每个对象单独注册） */
    printf("[SNMP] Registering XG1X2-MIB handlers...\n");
    netsnmp_handler_registration *r;

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceStatus", handle_device_status,
        oid_device_status, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceStatus\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceStatus\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SwitchPort", handle_switch_port,
        oid_switch_port, OID_LEN, HANDLER_CAN_RWRITE);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SwitchPort [RW]\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SwitchPort\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SwitchCount", handle_switch_count,
        oid_switch_count, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SwitchCount\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SwitchCount\n");

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceModel", handle_device_model,
        oid_device_model, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceModel\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceModel\n");

    r = netsnmp_create_handler_registration(
        "xg1x2DeviceSerial", handle_device_serial,
        oid_device_serial, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2DeviceSerial\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2DeviceSerial\n");

    r = netsnmp_create_handler_registration(
        "xg1x2SoftwareVersion", handle_sw_version,
        oid_sw_version, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2SoftwareVersion\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2SoftwareVersion\n");

    r = netsnmp_create_handler_registration(
        "xg1x2Uptime", handle_uptime,
        oid_uptime, OID_LEN, HANDLER_CAN_RONLY);
    if (r && netsnmp_register_handler(r) == SNMPERR_SUCCESS)
        printf("[SNMP]   OK: xg1x2Uptime\n");
    else fprintf(stderr, "[SNMP]   FAIL: xg1x2Uptime\n");

    /* 初始化 SNMP 库（启动 AgentX 子代理连接） */
    /* 初始化 MIB 模块（snmpd 源码里的关键步骤） */
    printf("[SNMP] init_mib_modules()...\n");
    init_mib_modules();

    /* 初始化 SNMP 库 */
    printf("[SNMP] init_snmp(\"xg1x2_snmp\")...\n");
    init_snmp("xg1x2_snmp");
    printf("[SNMP] init_snmp done.\n");

    /* 启动 AgentX 子代理连接（snmpd 里的 init_master_agent 调用） */
    printf("[SNMP] init_master_agent()...\n");
    int r = init_master_agent();
    if (r != 0) {
        fprintf(stderr, "[SNMP] init_master_agent failed (ret=%d)\n", r);
    } else {
        printf("[SNMP] init_master_agent done.\n");
    }

    printf("\n[SNMP] Registered OIDs:\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.1 - xg1x2DeviceStatus    [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.2 - xg1x2SwitchPort     [RW]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.3 - xg1x2SwitchCount     [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.4 - xg1x2DeviceModel      [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.5 - xg1x2DeviceSerial    [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.6 - xg1x2SoftwareVersion [RO]\n");
    printf("       1.3.6.1.4.1.60401.1.100.1.1.7 - xg1x2Uptime          [RO]\n");
    printf("\n[SNMP] Waiting for SNMP requests (AgentX)...\n");

    /* 主事件循环 */
    while (g_running) {
        int fds;
        fd_set fdset;
        struct timeval tv = { 1, 0 };  /* 1秒超时 */

        FD_ZERO(&fdset);
        snmp_select_info(&fds, &fdset, &tv, NULL);
        fds = select(fds, &fdset, NULL, NULL, &tv);

        if (fds > 0) {
            snmp_read(&fdset);
        } else if (fds < 0 && errno == EINTR) {
            continue;
        } else if (fds == 0) {
            /* 超时：处理定时任务（AgentX 重连等） */
            snmp_timeout();
        }
    }

    printf("[SNMP] Shutting down...\n");
    snmp_shutdown("xg1x2_snmp");
    shutdown_agent();
    SOCK_CLEANUP;
    printf("[SNMP] Done.\n");
    return 0;
}
