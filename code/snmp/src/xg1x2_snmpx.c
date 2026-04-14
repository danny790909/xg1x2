#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/select.h>
#include <fcntl.h>
#include "snmp_xgx.h"
/* ---------- 基本常量 ---------- */
#define SNMP_PORT 161
#define TRAP_PORT 162
#define BUFFER_SIZE 65536

/* SNMP 版本 */
#define SNMP_V1 0
#define SNMP_V2C 1
#define SNMP_V3 3

/* PDU 类型 (v1/v2c) */
#define PDU_GET_REQUEST     0xA0
#define PDU_GET_NEXT_REQUEST 0xA1
#define PDU_GET_RESPONSE    0xA2
#define PDU_SET_REQUEST     0xA3
#define PDU_TRAP_V1         0xA4
#define PDU_GET_BULK_REQUEST 0xA5
#define PDU_INFORM_REQUEST  0xA6
#define PDU_TRAP_V2         0xA7

/* BER 类型标签 */
#define BER_TYPE_BOOLEAN    0x01
#define BER_TYPE_INTEGER    0x02
#define BER_TYPE_BITSTRING  0x03
#define BER_TYPE_OCTETSTR   0x04
#define BER_TYPE_NULL       0x05
#define BER_TYPE_OID        0x06
#define BER_TYPE_SEQUENCE   0x30

/* 错误状态 */
#define SNMP_ERR_NOERROR        0
#define SNMP_ERR_TOOBIG         1
#define SNMP_ERR_NOSUCHNAME     2
#define SNMP_ERR_BADVALUE       3
#define SNMP_ERR_READONLY       4
#define SNMP_ERR_GENERR         5
#define SNMP_ERR_NOSUCHOBJECT   0x80
#define SNMP_ERR_NOSUCHINSTANCE 0x81
#define SNMP_ERR_ENDOFMIBVIEW   0x82


/* ---------- OID 数据结构 ---------- */
typedef struct {
    int len;
    int *oids;
} oid_t;

/* 变量绑定 */
typedef struct varbind {
    oid_t name;
    int type;           /* BER 类型 */
    void *value;
    int value_len;
    struct varbind *next;
} varbind_t;

/* PDU 结构 */
typedef struct {
    int req_id;
    int error_status;
    int error_index;
    varbind_t *varbind_list;
    int non_repeaters;   /* getbulk 专用 */
    int max_repetitions;
} pdu_t;

/* ---------- 全局 MIB 数据 ---------- */
static int sysUpTime_value = 0;
static char sysDescr_value[] = "Simple SNMP Agent";

static char sysObjectID_value[] = "1.3.6.1.4.1.60401.1.100";
/* ===== 设备信息组 ===== */
static char oid_device_status[]   = "1.3.6.1.4.1.60401.1.100.1.1.1";    /* 设备状态 整型*/
static char oid_device_currport[] = "1.3.6.1.4.1.60401.1.100.1.1.2";    /* 光路当前处于哪个port，1和2是正常，0是异常 整型*/
static char oid_device_model[]    = "1.3.6.1.4.1.60401.1.100.1.1.3";    /* 设备类型 字符串*/
static char oid_device_serial[]   = "1.3.6.1.4.1.60401.1.100.1.1.4";    /* 设备序列号 字符串*/
static char oid_device_version[]  = "1.3.6.1.4.1.60401.1.100.1.1.5";    /* 设备系统版本号 字符串*/
static char oid_device_uptime[]   = "1.3.6.1.4.1.60401.1.100.1.1.6";    /* 设备运行时间*/

/* ===== 告警信息组（trap OID 定义，通常仅做 Trap 参照） ===== */
static char oid_trap_sw1_on[]     = "1.3.6.1.4.1.60401.1.100.2.1.1";
static char oid_trap_sw2_on[]     = "1.3.6.1.4.1.60401.1.100.2.1.2";
static char oid_trap_sw1_unintended[]  = "1.3.6.1.4.1.60401.1.100.2.1.3";
static char oid_trap_sw2_unintended[]  = "1.3.6.1.4.1.60401.1.100.2.1.4";
static char oid_trap_poweron[]    = "1.3.6.1.4.1.60401.1.100.2.1.5";

int port_value = 0;
                                   

/* ---------- 辅助函数 ---------- */
void oid_free(oid_t *oid) {
    if (oid->oids) free(oid->oids);
    oid->oids = NULL;
    oid->len = 0;
}

oid_t oid_from_str(const char *str) {
    oid_t oid;
    oid.oids = NULL;
    oid.len = 0;
    char *dup = strdup(str);
    char *token = strtok(dup, ".");
    while (token) {
        oid.oids = realloc(oid.oids, (oid.len + 1) * sizeof(int));
        oid.oids[oid.len++] = atoi(token);
        token = strtok(NULL, ".");
    }
    free(dup);
    return oid;
}

char *oid_to_str(oid_t *oid) {
    if (oid->len == 0) return strdup("");
    int size = 0;
    for (int i = 0; i < oid->len; i++)
        size += snprintf(NULL, 0, "%d.", oid->oids[i]);
    char *buf = malloc(size + 1);
    char *p = buf;
    for (int i = 0; i < oid->len; i++) {
        p += sprintf(p, "%d", oid->oids[i]);
        if (i != oid->len - 1) *p++ = '.';
    }
    *p = '\0';
    return buf;
}

/* ---------- BER 编解码函数 ---------- */
int ber_encode_int(unsigned char *buf, int value) {
    if (value == 0) {
        buf[0] = BER_TYPE_INTEGER;
        buf[1] = 1;
        buf[2] = 0;
        return 3;
    }
    unsigned int v = (value < 0) ? -value : value;
    int bytes = 0;
    while (v) { bytes++; v >>= 8; }
    if (value < 0) bytes++;
    buf[0] = BER_TYPE_INTEGER;
    buf[1] = bytes;
    int start = 2;
    if (value < 0) {
        buf[start++] = 0xFF;
        bytes--;
    }
    v = (value < 0) ? -value : value;
    for (int i = bytes - 1; i >= 0; i--) {
        buf[start + i] = v & 0xFF;
        v >>= 8;
    }
    return 2 + bytes;
}

int ber_decode_int(unsigned char *buf, int *value) {
    if (buf[0] != BER_TYPE_INTEGER) return -1;
    int len = buf[1];
    *value = 0;
    for (int i = 0; i < len; i++) {
        *value = (*value << 8) | buf[2 + i];
    }
    if (len > 0 && (buf[2] & 0x80)) {
        *value = -((~(*value) + 1) & 0x7FFFFFFF);
    }
    return 2 + len;
}

int ber_encode_oid(unsigned char *buf, oid_t *oid) {
    if (oid->len < 2) return -1;
    buf[0] = BER_TYPE_OID;
    int sub_ids[128];
    int sub_count = 0;
    sub_ids[sub_count++] = oid->oids[0] * 40 + oid->oids[1];
    for (int i = 2; i < oid->len; i++) {
        int val = oid->oids[i];
        if (val < 128) {
            sub_ids[sub_count++] = val;
        } else {
            int bytes[5], cnt = 0;
            while (val) {
                bytes[cnt++] = val & 0x7F;
                val >>= 7;
            }
            for (int j = cnt - 1; j >= 0; j--) {
                sub_ids[sub_count++] = bytes[j] | (j > 0 ? 0x80 : 0x00);
            }
        }
    }
    int len = sub_count;
    buf[1] = len;
    for (int i = 0; i < len; i++)
        buf[2 + i] = sub_ids[i];
    return 2 + len;
}

int ber_decode_oid(unsigned char *buf, oid_t *oid) {
    if (buf[0] != BER_TYPE_OID) return -1;
    int len = buf[1];
    oid->len = 0;
    oid->oids = malloc(64 * sizeof(int));
    int first = buf[2];
    oid->oids[oid->len++] = first / 40;
    oid->oids[oid->len++] = first % 40;
    int pos = 3;
    while (pos - 2 < len) {
        int val = 0;
        while (pos - 2 < len && (buf[pos] & 0x80)) {
            val = (val << 7) | (buf[pos] & 0x7F);
            pos++;
        }
        if (pos - 2 < len) {
            val = (val << 7) | buf[pos];
            pos++;
        }
        oid->oids = realloc(oid->oids, (oid->len + 1) * sizeof(int));
        oid->oids[oid->len++] = val;
    }
    return 2 + len;
}

int ber_encode_string(unsigned char *buf, const char *str, int str_len) {
    buf[0] = BER_TYPE_OCTETSTR;
    buf[1] = str_len;
    memcpy(buf + 2, str, str_len);
    return 2 + str_len;
}

int ber_decode_string(unsigned char *buf, char **out, int *out_len) {
    if (buf[0] != BER_TYPE_OCTETSTR) return -1;
    int len = buf[1];
    *out = malloc(len + 1);
    memcpy(*out, buf + 2, len);
    (*out)[len] = '\0';
    *out_len = len;
    return 2 + len;
}

int ber_encode_null(unsigned char *buf) {
    buf[0] = BER_TYPE_NULL;
    buf[1] = 0;
    return 2;
}

int ber_encode_sequence_header(unsigned char *buf, int content_len) {
    buf[0] = BER_TYPE_SEQUENCE;
    if (content_len < 128) {
        buf[1] = content_len;
        return 2;
    } else {
        buf[1] = 0x82;
        buf[2] = (content_len >> 8) & 0xFF;
        buf[3] = content_len & 0xFF;
        return 4;
    }
}

/* ---------- 解析变量绑定列表 ---------- */
varbind_t* parse_varbind_list(unsigned char *data, int len) {
    varbind_t *head = NULL, *tail = NULL;
    int pos = 0;
    while (pos < len) {
        if (data[pos] != BER_TYPE_SEQUENCE) break;
        int seq_len = data[pos + 1];
        int inner_pos = pos + 2;
        /* 解析 OID */
        oid_t name;
        int consumed = ber_decode_oid(data + inner_pos, &name);
        if (consumed < 0) break;
        inner_pos += consumed;
        /* 解析 Value */
        unsigned char type = data[inner_pos];
        void *value = NULL;
        int val_len = 0;
        if (type == BER_TYPE_INTEGER) {
            int int_val;
            ber_decode_int(data + inner_pos, &int_val);
            value = malloc(sizeof(int));
            *(int*)value = int_val;
            val_len = sizeof(int);
        } else if (type == BER_TYPE_OCTETSTR) {
            char *str;
            ber_decode_string(data + inner_pos, (char**)&value, &val_len);
        } else if (type == BER_TYPE_NULL) {
            value = NULL;
            val_len = 0;
        }
        varbind_t *vb = malloc(sizeof(varbind_t));
        vb->name = name;
        vb->type = type;
        vb->value = value;
        vb->value_len = val_len;
        vb->next = NULL;
        if (!head) head = vb;
        else tail->next = vb;
        tail = vb;
        /* 跳过当前变量绑定 */
        int value_total_len = 2 + data[inner_pos + 1];
        pos = inner_pos + value_total_len;
    }
    return head;
}

/* 构建响应 PDU */
unsigned char* build_response_pdu(pdu_t *pdu, int *out_len) {
    unsigned char *buf = malloc(65536);
    unsigned char vb_buf[65536];
    int vb_len = 0;
    varbind_t *vb = pdu->varbind_list;
    while (vb) {
        unsigned char single[16384];
        int pos = 0;
        int oid_len = ber_encode_oid(single + pos, &vb->name);
        pos += oid_len;
        if (vb->type == BER_TYPE_INTEGER && vb->value) {
            pos += ber_encode_int(single + pos, *(int*)vb->value);
        } else if (vb->type == BER_TYPE_OCTETSTR && vb->value) {
            pos += ber_encode_string(single + pos, (char*)vb->value, vb->value_len);
        } else {
            pos += ber_encode_null(single + pos);
        }
        unsigned char seq[16384];
        int seq_hdr_len = ber_encode_sequence_header(seq, pos);
        memcpy(seq + seq_hdr_len, single, pos);
        memcpy(vb_buf + vb_len, seq, seq_hdr_len + pos);
        vb_len += seq_hdr_len + pos;
        vb = vb->next;
    }
    unsigned char pdu_body[65536];
    int body_pos = 0;
    body_pos += ber_encode_int(pdu_body + body_pos, pdu->req_id);
    body_pos += ber_encode_int(pdu_body + body_pos, pdu->error_status);
    body_pos += ber_encode_int(pdu_body + body_pos, pdu->error_index);
    int vb_hdr_len = ber_encode_sequence_header(pdu_body + body_pos, vb_len);
    body_pos += vb_hdr_len;
    memcpy(pdu_body + body_pos, vb_buf, vb_len);
    body_pos += vb_len;
    unsigned char pdu_seq[65536];
    pdu_seq[0] = PDU_GET_RESPONSE;
    if (body_pos < 128) {
        pdu_seq[1] = body_pos;
        memcpy(pdu_seq + 2, pdu_body, body_pos);
        *out_len = body_pos + 2;
    } else {
        pdu_seq[1] = 0x82;
        pdu_seq[2] = (body_pos >> 8) & 0xFF;
        pdu_seq[3] = body_pos & 0xFF;
        memcpy(pdu_seq + 4, pdu_body, body_pos);
        *out_len = body_pos + 4;
    }
    memcpy(buf, pdu_seq, *out_len);
    return buf;
}

/* ---------- 请求处理函数 ---------- */
void process_get(pdu_t *pdu) {
    xg_snmp_refresh();
    printf("  -> Processing Get request\n");
    varbind_t *vb = pdu->varbind_list;
    while (vb) {
        char *oid_str = oid_to_str(&vb->name);
        
        printf("     Get OID: %s\n", oid_str);
        if (strcmp(oid_str, oid_device_status) == 0) {                  //"1.3.6.1.4.1.60401.1.100.1.1.1"        
            vb->type = BER_TYPE_INTEGER;
            int *val = malloc(sizeof(int));
            *val = g_xg.dev_status;
            vb->value = val;
        } else if (strcmp(oid_str, oid_device_currport) == 0) {         //"1.3.6.1.4.1.60401.1.100.1.1.2"
            vb->type = BER_TYPE_INTEGER;
            int *val = malloc(sizeof(int));
            *val = g_xg.current_port;
            vb->value = val;
        } else if (strcmp(oid_str, oid_device_model) == 0) {            //"1.3.6.1.4.1.60401.1.100.1.1.3"
            vb->type = BER_TYPE_OCTETSTR;
            vb->value = strdup(g_xg.model); 
            vb->value_len = strlen(g_xg.model);             
        } else if (strcmp(oid_str, oid_device_serial) == 0) {           //"1.3.6.1.4.1.60401.1.100.1.1.4"
            vb->type = BER_TYPE_OCTETSTR;
            vb->value = strdup(g_xg.serial); 
            vb->value_len = strlen(g_xg.serial);                                    
        } else if (strcmp(oid_str, oid_device_version) == 0) {          //"1.3.6.1.4.1.60401.1.100.1.1.5"
            vb->type = BER_TYPE_OCTETSTR;
            vb->value = strdup(g_xg.sw_version); 
            vb->value_len = strlen(g_xg.sw_version);  
        } else if (strcmp(oid_str, oid_device_uptime) == 0) {           //"1.3.6.1.4.1.60401.1.100.1.1.6"
            vb->type = BER_TYPE_INTEGER;
            int *val = malloc(sizeof(int));
            *val = g_xg.uptime_sec;
            vb->value = val;
        } else {
            vb->type = BER_TYPE_NULL;
            vb->value = NULL;
            pdu->error_status = SNMP_ERR_NOSUCHNAME;
        }
        free(oid_str);
        vb = vb->next;
    }
}

void process_set(pdu_t *pdu) {
    printf("  -> Processing Set request\n");
    varbind_t *vb = pdu->varbind_list;
    while (vb) {
        char *oid_str = oid_to_str(&vb->name);
        printf("     Set OID: %s\n", oid_str);
        if (strcmp(oid_str, "1.3.6.1.4.1.60401.1.100.2.1.1") == 0) {
            if (vb->type == BER_TYPE_INTEGER && vb->value) {
                int new_val = *(int*)vb->value;
                port_value = new_val;
                printf("        -> port set to %d\n", new_val);
                /* 发送 Trap (函数定义在后面) */
            } else {
                pdu->error_status = SNMP_ERR_BADVALUE;
            }
        } else if (strcmp(oid_str, "1.3.6.1.4.1.60401.1.100.2.1.2") == 0) {
            if (vb->type == BER_TYPE_INTEGER && vb->value) {
                int new_val = *(int*)vb->value;
                port_value = new_val;
                printf("        -> port set to %d\n", new_val);
                /* 发送 Trap (函数定义在后面) */
            } else {
                pdu->error_status = SNMP_ERR_BADVALUE;
            }            
        } else {
            pdu->error_status = SNMP_ERR_NOSUCHNAME;
        }
        free(oid_str);
        vb = vb->next;
    }
}

oid_t find_next_oid(oid_t *current) {
    static const char *mib_nodes[] = {
        "1.3.6.1.4.1.60401.1.100.1.1.1",
        "1.3.6.1.4.1.60401.1.100.1.1.2",
        "1.3.6.1.4.1.60401.1.100.1.1.3",
        "1.3.6.1.4.1.60401.1.100.1.1.4",
        "1.3.6.1.4.1.60401.1.100.1.1.5",
        "1.3.6.1.4.1.60401.1.100.1.1.6",
        NULL
    };
    char *cur_str = oid_to_str(current);
    for (int i = 0; mib_nodes[i]; i++) {
        if (strcmp(cur_str, mib_nodes[i]) < 0) {
            oid_t next = oid_from_str(mib_nodes[i]);
            free(cur_str);
            return next;
        }
    }
    free(cur_str);
    return (oid_t){0, NULL};
}

void process_getnext(pdu_t *pdu) {
    xg_snmp_refresh();
    printf("  -> Processing GetNext request\n");
    varbind_t *vb = pdu->varbind_list;
    while (vb) {
        char *oid_str = oid_to_str(&vb->name);
        printf("     GetNext from OID: %s\n", oid_str);
        free(oid_str);
        oid_t next_oid = find_next_oid(&vb->name);
        if (next_oid.oids) {
            oid_free(&vb->name);
            vb->name = next_oid;
            char *next_str = oid_to_str(&vb->name);
            printf("     Next OID: %s\n", next_str);
            free(next_str);
            char *oid_str2 = oid_to_str(&vb->name);
            if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.1") == 0) {
                vb->type = BER_TYPE_INTEGER;
                int *val = malloc(sizeof(int));
                *val = g_xg.dev_status;
                vb->value = val;                
            } else if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.2") == 0) {
                vb->type = BER_TYPE_INTEGER;
                int *val = malloc(sizeof(int));
                *val = g_xg.current_port;
                vb->value = val;
            } else if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.3") == 0) {
                vb->type = BER_TYPE_OCTETSTR;
                vb->value = strdup(g_xg.model); 
                vb->value_len = strlen(g_xg.model);                   
            } else if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.4") == 0) {
                vb->type = BER_TYPE_OCTETSTR; 
                vb->value = strdup(g_xg.serial); 
                vb->value_len = strlen(g_xg.serial);                      
            } else if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.5") == 0) {
                vb->type = BER_TYPE_OCTETSTR;
                vb->value = strdup(g_xg.sw_version); 
                vb->value_len = strlen(g_xg.sw_version); 
            } else if (strcmp(oid_str2, "1.3.6.1.4.1.60401.1.100.1.1.6") == 0) {
                vb->type = BER_TYPE_INTEGER;
                int *val = malloc(sizeof(int));
                *val = g_xg.uptime_sec;
                vb->value = val;                                 
            } else {
                vb->type = BER_TYPE_NULL;
                vb->value = NULL;
            }
            free(oid_str2);
        } else {
            pdu->error_status = SNMP_ERR_ENDOFMIBVIEW;
        }
        vb = vb->next;
    }
}

void process_getbulk(pdu_t *pdu) {
    printf("  -> Processing GetBulk request (max_repetitions=%d)\n", pdu->max_repetitions);
    for (int i = 0; i < pdu->max_repetitions; i++) {
        process_getnext(pdu);
    }
}

/* ---------- Trap 发送 ---------- */
void send_trap(int value) {
    /* 发送到所有 Trap 目标 */
    printf("[SNMP-TRAP] Sending trap count: %d\n", g_snmp_cfg.trap_count);
    for (int i = 0; i < g_snmp_cfg.trap_count; i++) {
        printf("[SNMP-TRAP] trap address:port %s:%d\n",
               g_snmp_cfg.trap_addrs[i], g_snmp_cfg.trap_ports[i]);        
        if (g_snmp_cfg.trap_addrs[i][0] == '\0')
            continue;

        printf("  Sending trap: value=%d\n", value);
        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock < 0) return;
        struct sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons((uint16_t)g_snmp_cfg.trap_ports[i]);
        inet_aton(g_snmp_cfg.trap_addrs[i], &addr.sin_addr);
        unsigned char buf[BUFFER_SIZE];
        int pos = 0;
        pos += ber_encode_int(buf + pos, SNMP_V2C);
        pos += ber_encode_string(buf + pos, "public", 6);
        buf[pos++] = PDU_TRAP_V2;
        int pdu_len_pos = pos;
        buf[pos++] = 0; // 临时
        pos += ber_encode_int(buf + pos, 12345);
        pos += ber_encode_int(buf + pos, 0);
        pos += ber_encode_int(buf + pos, 0);
        unsigned char vbl[BUFFER_SIZE];
        int vbl_len = 0;
        oid_t val_oid;
        if (value == 1) {
            val_oid =  oid_from_str("1.3.6.1.4.1.60401.1.100.2.1.1");     
        } else if (value == 2){
            val_oid =  oid_from_str("1.3.6.1.4.1.60401.1.100.2.1.2"); 
        } else {
            val_oid =  oid_from_str("1.3.6.1.4.1.60401.1.100.2.1.5"); 
        }
        vbl_len += ber_encode_oid(vbl + vbl_len, &val_oid);
        vbl_len += ber_encode_int(vbl + vbl_len, value);    
        unsigned char vbl_seq[BUFFER_SIZE];
        int vbl_seq_len = ber_encode_sequence_header(vbl_seq, vbl_len);
        memcpy(vbl_seq + vbl_seq_len, vbl, vbl_len);
        memcpy(buf + pos, vbl_seq, vbl_seq_len + vbl_len);
        pos += vbl_seq_len + vbl_len;
        int pdu_len = pos - pdu_len_pos - 1;
        buf[pdu_len_pos] = pdu_len;
        unsigned char final[BUFFER_SIZE];
        int final_len = ber_encode_sequence_header(final, pos);
        memcpy(final + final_len, buf, pos);
        final_len += pos;
        ssize_t sent = sendto(sock, final, final_len, 0, (struct sockaddr*)&addr, sizeof(addr));
        if (sent > 0) {
            printf("[SNMP-TRAP] Sent trap to %s:%d (%zd bytes)\n",
                   g_snmp_cfg.trap_addrs[i], g_snmp_cfg.trap_ports[i], sent);
        } else {
            fprintf(stderr, "[SNMP-TRAP] Send failed: %s\n", strerror(errno));
        }
        close(sock);
        oid_free(&val_oid);
        printf("  Trap sent\n");
    }    
}



static volatile int g_running = 1;
int g_snmp_sock = -1;  /* 供 snmp_xg.c 的 trap 线程使用 */

static void sig_handler(int sig)
{
    (void)sig;
    g_running = 0;
    if (g_snmp_sock >= 0) shutdown(g_snmp_sock, SHUT_RDWR);
}

/* ---------- 主代理循环 ---------- */
int main() {
    signal(SIGTERM, sig_handler);
    signal(SIGINT, sig_handler);

    xg_snmp_load_config("/mnt/UDISK/xg1x2/param/config.json");
    xg_snmp_load_trap_config("/mnt/UDISK/xg1x2/param/snmp_trap.cfg");
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        exit(1);
    }
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)g_snmp_cfg.snmp_port);
    addr.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "[SNMP] bind port %d failed: %s\n",
                g_snmp_cfg.snmp_port, strerror(errno));
        perror("bind");
        close(sock);
        exit(1);
    }
    printf("[SNMP] agent listening on port %d\n", g_snmp_cfg.snmp_port);

        /* 初始化 UDS（连接 core） */
    if (xg_snmp_uds_init() < 0) {
        printf("[SNMP] UDS: running in cached mode (core not connected)\n");
    } else {
        printf("[SNMP] UDS connected to xg1x2_core\n");
    }

    /* 刷新一次状态 */
    xg_snmp_refresh();
    printf("[SNMP] xg_snmp_refresh\n");
    /* 启动 Trap 监听线程 */
    trap_thread_start();
    printf("[SNMP] trap_thread_start\n");

    unsigned char buffer[BUFFER_SIZE];
    struct sockaddr_in client;
    socklen_t client_len = sizeof(client);
    while (g_running) {
        int len = recvfrom(sock, buffer, BUFFER_SIZE, 0, (struct sockaddr*)&client, &client_len);
        if (len < 0) {
            perror("recvfrom");
            continue;
        }
        printf("\nReceived %d bytes from %s:%d\n", len, inet_ntoa(client.sin_addr), ntohs(client.sin_port));
        
        /* 打印原始十六进制（前64字节） */
        printf("Raw hex: ");
        for (int i = 0; i < len && i < 64; i++) {
            printf("%02x ", buffer[i]);
            if ((i+1) % 16 == 0) printf("\n         ");
        }
        printf("\n");
        
        /* 解析外层序列 */
        if (buffer[0] != 0x30) {
            printf("Error: first byte is 0x%02x, expected 0x30 (SEQUENCE)\n", buffer[0]);
            continue;
        }
        int outer_len = buffer[1];
        int pos = 2;
        if (outer_len & 0x80) {
            int len_bytes = outer_len & 0x7F;
            outer_len = 0;
            for (int i = 0; i < len_bytes; i++) {
                outer_len = (outer_len << 8) | buffer[2 + i];
            }
            pos = 2 + len_bytes;
            printf("Outer sequence length (long form): %d bytes, content length = %d\n", len_bytes, outer_len);
        } else {
            printf("Outer sequence length: %d bytes\n", outer_len);
        }
        
        /* 解析版本 */
        if (buffer[pos] != 0x02) {
            printf("Error at position %d: expected INTEGER (0x02), got 0x%02x\n", pos, buffer[pos]);
            continue;
        }
        int version;
        int consumed = ber_decode_int(buffer + pos, &version);
        if (consumed < 0) {
            printf("Failed to decode version\n");
            continue;
        }
        printf("Version: %d (consumed %d bytes)\n", version, consumed);
        pos += consumed;
        
        /* 解析 community */
        if (buffer[pos] != 0x04) {
            printf("Error at position %d: expected OCTET STRING (0x04), got 0x%02x\n", pos, buffer[pos]);
            continue;
        }
        int comm_len = buffer[pos+1];
        char *community = NULL;
        if (comm_len & 0x80) {
            int len_bytes = comm_len & 0x7F;
            comm_len = 0;
            for (int i = 0; i < len_bytes; i++) {
                comm_len = (comm_len << 8) | buffer[pos+2+i];
            }
            community = malloc(comm_len + 1);
            memcpy(community, buffer + pos + 2 + len_bytes, comm_len);
            community[comm_len] = '\0';
            pos += 2 + len_bytes + comm_len;
        } else {
            community = malloc(comm_len + 1);
            memcpy(community, buffer + pos + 2, comm_len);
            community[comm_len] = '\0';
            pos += 2 + comm_len;
        }
        printf("Community: '%s' (length %d)\n", community, comm_len);
        
        /* 解析 PDU 类型 */
        if (pos >= len) {
            printf("Truncated packet, no PDU type\n");
            free(community);
            continue;
        }
        int pdu_type = buffer[pos];
        printf("PDU type: 0x%02X ", pdu_type);
        switch(pdu_type) {
            case PDU_GET_REQUEST: printf("(GET_REQUEST)\n"); break;
            case PDU_GET_NEXT_REQUEST: printf("(GET_NEXT_REQUEST)\n"); break;
            case PDU_SET_REQUEST: printf("(SET_REQUEST)\n"); break;
            case PDU_GET_BULK_REQUEST: printf("(GET_BULK_REQUEST)\n"); break;
            default: printf("(UNKNOWN)\n"); break;
        }
        pos++;
        if (pos >= len) {
            printf("Truncated after PDU tag\n");
            free(community);
            continue;
        }
        int pdu_len = buffer[pos];
        pos++;
        printf("PDU length field: %d\n", pdu_len);
        
        /* 解析 request-id, error-status, error-index */
        if (pos + 2 >= len) {
            printf("Truncated PDU\n");
            free(community);
            continue;
        }
        int req_id, error_status, error_index;
        consumed = ber_decode_int(buffer + pos, &req_id);
        if (consumed < 0) { free(community); continue; }
        pos += consumed;
        consumed = ber_decode_int(buffer + pos, &error_status);
        if (consumed < 0) { free(community); continue; }
        pos += consumed;
        consumed = ber_decode_int(buffer + pos, &error_index);
        if (consumed < 0) { free(community); continue; }
        pos += consumed;
        printf("Request ID: %d, error-status: %d, error-index: %d\n", req_id, error_status, error_index);
        
        /* 解析 varbind list 序列 */
        if (pos >= len || buffer[pos] != BER_TYPE_SEQUENCE) {
            printf("Missing varbind list\n");
            free(community);
            continue;
        }
        int vb_seq_len = buffer[pos+1];
        varbind_t *varbinds = parse_varbind_list(buffer + pos + 2, vb_seq_len);
        pos += 2 + vb_seq_len;
        
        /* 构造请求 PDU */
        pdu_t req_pdu;
        req_pdu.req_id = req_id;
        req_pdu.error_status = error_status;
        req_pdu.error_index = error_index;
        req_pdu.varbind_list = varbinds;
        req_pdu.non_repeaters = 0;
        req_pdu.max_repetitions = 0;
        
        /* 对于 GetBulk，额外解析 non_repeaters 和 max_repetitions */
        if (pdu_type == PDU_GET_BULK_REQUEST) {
            /* 注意：GetBulk 的 PDU 中 request-id, error-status, error-index 之后是 non-repeaters 和 max-repetitions */
            /* 这里简单重新从缓冲区提取，实际应基于 pos 之前的值，但 pos 已移动到 varbind 之后 */
            /* 为简化，我们假设前面的解析正确，从报文中重新定位 */
            int bulk_pos = 2 + (buffer[1] & 0x7F) + consumed + comm_len + 2; // 粗略
            // 更可靠：从原始 buffer 中解析 non_repeaters 和 max_repetitions
            // 我们临时使用固定值 0 和 2，避免复杂
            req_pdu.non_repeaters = 0;
            req_pdu.max_repetitions = 2;
            printf("GetBulk: using default non_repeaters=0, max_repetitions=2\n");
        }
        
        /* 处理请求 */
        pdu_t resp_pdu = req_pdu;
        resp_pdu.error_status = 0;
        resp_pdu.error_index = 0;
        if (pdu_type == PDU_GET_REQUEST) {
            process_get(&resp_pdu);
        } else if (pdu_type == PDU_SET_REQUEST) {
            process_set(&resp_pdu);
        } else if (pdu_type == PDU_GET_NEXT_REQUEST) {
            process_getnext(&resp_pdu);
        } else if (pdu_type == PDU_GET_BULK_REQUEST) {
            process_getbulk(&resp_pdu);
        } else {
            resp_pdu.error_status = SNMP_ERR_GENERR;
        }
        
        /* 构建响应 */
        int out_len;
        unsigned char *response = build_response_pdu(&resp_pdu, &out_len);
        printf("Built response PDU length: %d\n", out_len);
        
        /* 包装完整消息 */
        unsigned char whole[BUFFER_SIZE];
        int whole_pos = 0;
        whole_pos += ber_encode_int(whole + whole_pos, version);
        whole_pos += ber_encode_string(whole + whole_pos, community, comm_len);
        memcpy(whole + whole_pos, response, out_len);
        whole_pos += out_len;
        unsigned char final[BUFFER_SIZE];
        int final_len = ber_encode_sequence_header(final, whole_pos);
        memcpy(final + final_len, whole, whole_pos);
        final_len += whole_pos;
        int sent = sendto(sock, final, final_len, 0, (struct sockaddr*)&client, client_len);
        printf("Sent %d bytes response: ", sent);
        for (int i = 0; i < final_len && i < 80; i++) printf("%02X ", final[i]);
        printf("\n");

        /* 释放内存 */
        free(community);
        free(response);
        varbind_t *vb = req_pdu.varbind_list;
        while (vb) {
            oid_free(&vb->name);
            if (vb->value) free(vb->value);
            varbind_t *next = vb->next;
            free(vb);
            vb = next;
        }
        
        /* 更新 sysUpTime */
        sysUpTime_value += 10;
    }
    close(sock);
    return 0;
}