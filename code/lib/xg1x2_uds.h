/**
 * @file xg1x2_uds.h
 * @brief UDS通信库头文件
 */

#ifndef _XG1X2_UDS_H_
#define _XG1X2_UDS_H_

#include <stdint.h>
#include <sys/socket.h>
#include <sys/un.h>

/* UDS 客户端 */
struct xg_uds_client_s {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
    uint32_t            seq;
};
typedef struct xg_uds_client_s xg_uds_client_t;

/* UDS 服务器端 */
struct xg_uds_server_s {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
};
typedef struct xg_uds_server_s xg_uds_server_t;

/* 客户端函数 */
xg_uds_client_t* xg_uds_client_create(const char *sock_path);
int xg_uds_client_connect(xg_uds_client_t *client);
void xg_uds_client_disconnect(xg_uds_client_t *client);
void xg_uds_client_destroy(xg_uds_client_t *client);
int xg_uds_client_send(xg_uds_client_t *client, uint8_t type, uint16_t cmd, 
                       const void *data, uint32_t data_len);
int xg_uds_client_recv(xg_uds_client_t *client, uint8_t *type, uint16_t *cmd,
                       void *data, uint32_t *data_len, int timeout_ms);
int xg_uds_client_call(xg_uds_client_t *client, uint16_t cmd, 
                       const void *send_data, uint32_t send_len,
                       void *recv_data, uint32_t *recv_len, int timeout_ms);

/* 服务器端函数 */
xg_uds_server_t* xg_uds_server_create(const char *sock_path);
int xg_uds_server_start(xg_uds_server_t *server, int backlog);
void xg_uds_server_stop(xg_uds_server_t *server);
void xg_uds_server_destroy(xg_uds_server_t *server);
int xg_uds_server_accept(xg_uds_server_t *server);

/* 接收/发送 */
int xg_uds_recv(int fd, uint8_t *type, uint16_t *cmd, void *data, uint32_t *data_len, int timeout_ms);
int xg_uds_send(int fd, uint8_t type, uint16_t cmd, const void *data, uint32_t data_len);

#endif /* _XG1X2_UDS_H_ */
