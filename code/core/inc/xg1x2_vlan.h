/* xg1x2_vlan.h - VLAN (802.1Q) 接口 */
#ifndef XG1X2_VLAN_H
#define XG1X2_VLAN_H

#include <stdint.h>
#include "xg1x2_common.h"

/*==============================================
 * 初始化
 *==============================================*/
void xg_vlan_init(void);

/*==============================================
 * 查询
 *==============================================*/
xg_vlan_config_t *xg_vlan_get_config(void);
xg_vlan_entry_t  *xg_vlan_find(uint8_t vid);

/*==============================================
 * 操作
 *==============================================*/
int xg_vlan_create(uint8_t vid, const char *name);
int xg_vlan_delete(uint8_t vid);
int xg_vlan_set_port(int port, uint8_t vid, uint8_t mode);  /* port: 0=mgmt0,1=port1,2=port2 */
int xg_vlan_apply(void);   /* 应用到 Linux 网络栈 (ARM) */

/*==============================================
 * 持久化
 *==============================================*/
int xg_vlan_save(void);
int xg_vlan_load(void);

/*==============================================
 * 业务层
 *==============================================*/
int xg_biz_vlan_get(void *buf, int buf_len);
int xg_biz_vlan_set(const void *data, int data_len);

#endif  /* XG1X2_VLAN_H */
