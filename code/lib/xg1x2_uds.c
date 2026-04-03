/**
 * @file xg1x2_uds.c
 * @brief Unix Domain Socket 通信封装库
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <arpa/inet.h>

#include "xg1x2_common.h"

/* ============================================
 * 错误码实现
 * ============================================ */
const char* xg_strerror(int err)
{
    static const char *err_strings[] = {
        "Success",                       /* 0 */
        "Unknown error",                 /* -1 */
        "Invalid parameter",             /* -2 */
        "Out of memory",                 /* -3 */
        "Operation timeout",             /* -4 */
        "I/O error",                     /* -5 */
        "Operation not supported",      /* -6 */
        "Permission denied",            /* -7 */
        "Not found",                     /* -8 */
        "Device or resource busy",      /* -9 */
        "Already exists",                /* -10 */
        "Not initialized",              /* -11 */
    };
    
    int idx = -err;
    if (idx < 0 || idx >= (int)(sizeof(err_strings) / sizeof(err_strings[0]))) {
        return err_strings[1];
    }
    return err_strings[idx];
}

/* ============================================
 * UDS 客户端实现
 * ============================================ */

typedef struct {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
    uint32_t            seq;
} xg_uds_client_t;

/**
 * @brief 创建UDS客户端
 */
xg_uds_client_t* xg_uds_client_create(const char *sock_path)
{
    if (!sock_path) {
        return NULL;
    }
    
    xg_uds_client_t *client = (xg_uds_client_t*)malloc(sizeof(xg_uds_client_t));
    if (!client) {
        return NULL;
    }
    
    memset(client, 0, sizeof(xg_uds_client_t));
    strncpy(client->socket_path, sock_path, sizeof(client->socket_path) - 1);
    
    return client;
}

/**
 * @brief 连接到UDS服务器
 */
int xg_uds_client_connect(xg_uds_client_t *client)
{
    if (!client) {
        return XG_ERR_INVALID_PARAM;
    }
    
    /* 创建socket */
    client->sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (client->sockfd < 0) {
        return XG_ERR;
    }
    
    /* 设置地址 */
    memset(&client->addr, 0, sizeof(client->addr));
    client->addr.sun_family = AF_UNIX;
    strncpy(client->addr.sun_path, client->socket_path, sizeof(client->addr.sun_path) - 1);
    
    /* 连接 */
    if (connect(client->sockfd, (struct sockaddr*)&client->addr, sizeof(client->addr)) < 0) {
        close(client->sockfd);
        client->sockfd = -1;
        return XG_ERR;
    }
    
    return XG_OK;
}

/**
 * @brief 断开连接
 */
void xg_uds_client_disconnect(xg_uds_client_t *client)
{
    if (client && client->sockfd >= 0) {
        close(client->sockfd);
        client->sockfd = -1;
    }
}

/**
 * @brief 销毁UDS客户端
 */
void xg_uds_client_destroy(xg_uds_client_t *client)
{
    if (client) {
        xg_uds_client_disconnect(client);
        free(client);
    }
}

/**
 * @brief 发送消息
 */
int xg_uds_client_send(xg_uds_client_t *client, uint8_t type, uint16_t cmd, 
                       const void *data, uint32_t data_len)
{
    if (!client || client->sockfd < 0) {
        return XG_ERR_NOT_INITIALIZED;
    }
    
    /* 构建消息头 */
    xg_uds_header_t header;
    header.magic = htonl(XG_UDS_MAGIC);
    header.version = htons(XG_UDS_VERSION);
    header.type = type;
    header.cmd = htons(cmd);
    header.length = htonl(data_len);
    header.seq = htonl(++client->seq);
    header.reserved = 0;
    
    /* 发送头 */
    ssize_t total = sizeof(header);
    ssize_t sent = 0;
    const uint8_t *buf = (const uint8_t*)&header;
    
    while (sent < total) {
        ssize_t n = send(client->sockfd, buf + sent, total - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        sent += n;
    }
    
    /* 发送数据 */
    if (data && data_len > 0) {
        buf = (const uint8_t*)data;
        total = data_len;
        sent = 0;
        
        while (sent < total) {
            ssize_t n = send(client->sockfd, buf + sent, total - sent, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            sent += n;
        }
    }
    
    return XG_OK;
}

/**
 * @brief 接收消息
 */
int xg_uds_client_recv(xg_uds_client_t *client, uint8_t *type, uint16_t *cmd,
                       void *data, uint32_t *data_len, int timeout_ms)
{
    if (!client || client->sockfd < 0) {
        return XG_ERR_NOT_INITIALIZED;
    }
    
    /* 使用select实现超时 */
    if (timeout_ms > 0) {
        fd_set rfds;
        struct timeval tv;
        
        FD_ZERO(&rfds);
        FD_SET(client->sockfd, &rfds);
        
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        
        int ret = select(client->sockfd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) {
            return XG_ERR_TIMEOUT;
        }
    }
    
    /* 接收头 */
    xg_uds_header_t header;
    ssize_t total = sizeof(header);
    ssize_t received = 0;
    uint8_t *buf = (uint8_t*)&header;
    
    while (received < total) {
        ssize_t n = recv(client->sockfd, buf + received, total - received, 0);
        if (n <= 0) {
            if (n == 0) {
                return XG_ERR;  /* 连接关闭 */
            }
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        received += n;
    }
    
    /* 解析头 */
    uint32_t magic = ntohl(header.magic);
    if (magic != XG_UDS_MAGIC) {
        return XG_ERR;
    }
    
    if (type) *type = header.type;
    if (cmd) *cmd = ntohs(header.cmd);
    
    uint32_t len = ntohl(header.length);
    if (data_len) *data_len = len;
    
    /* 接收数据 */
    if (data && len > 0) {
        /* 检查缓冲区大小 */
        if (data_len == NULL || len > *data_len) {
            return XG_ERR_NO_MEMORY;
        }
        
        total = len;
        received = 0;
        buf = (uint8_t*)data;
        
        while (received < total) {
            ssize_t n = recv(client->sockfd, buf + received, total - received, 0);
            if (n <= 0) {
                if (n == 0) {
                    return XG_ERR;
                }
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            received += n;
        }
    }
    
    return XG_OK;
}

/**
 * @brief 发送命令并等待响应
 */
int xg_uds_client_call(xg_uds_client_t *client, uint16_t cmd, 
                       const void *send_data, uint32_t send_len,
                       void *recv_data, uint32_t *recv_len, int timeout_ms)
{
    int ret;
    
    /* 发送请求 */
    ret = xg_uds_client_send(client, XG_MSG_TYPE_CMD, cmd, send_data, send_len);
    if (ret != XG_OK) {
        return ret;
    }
    
    /* 接收响应 */
    uint8_t rsp_type;
    uint16_t rsp_cmd;
    ret = xg_uds_client_recv(client, &rsp_type, &rsp_cmd, recv_data, recv_len, timeout_ms);
    if (ret != XG_OK) {
        return ret;
    }
    
    if (rsp_type != XG_MSG_TYPE_RSP) {
        return XG_ERR;
    }
    
    return XG_OK;
}

/* ============================================
 * UDS 服务器端实现
 * ============================================ */

typedef struct {
    int                 sockfd;
    char                socket_path[256];
    struct sockaddr_un  addr;
} xg_uds_server_t;

/**
 * @brief 创建UDS服务器
 */
xg_uds_server_t* xg_uds_server_create(const char *sock_path)
{
    if (!sock_path) {
        return NULL;
    }
    
    xg_uds_server_t *server = (xg_uds_server_t*)malloc(sizeof(xg_uds_server_t));
    if (!server) {
        return NULL;
    }
    
    memset(server, 0, sizeof(xg_uds_server_t));
    strncpy(server->socket_path, sock_path, sizeof(server->socket_path) - 1);
    
    return server;
}

/**
 * @brief 启动UDS服务器
 */
int xg_uds_server_start(xg_uds_server_t *server, int backlog)
{
    if (!server) {
        return XG_ERR_INVALID_PARAM;
    }
    
    /* 创建socket */
    server->sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server->sockfd < 0) {
        return XG_ERR;
    }
    
    /* 设置地址 */
    memset(&server->addr, 0, sizeof(server->addr));
    server->addr.sun_family = AF_UNIX;
    strncpy(server->addr.sun_path, server->socket_path, sizeof(server->addr.sun_path) - 1);
    
    /* 删除已存在的socket文件 */
    unlink(server->socket_path);
    
    /* 绑定 */
    if (bind(server->sockfd, (struct sockaddr*)&server->addr, sizeof(server->addr)) < 0) {
        close(server->sockfd);
        server->sockfd = -1;
        return XG_ERR;
    }
    
    /* 设置权限 */
    chmod(server->socket_path, 0777);
    
    /* 监听 */
    if (listen(server->sockfd, backlog > 0 ? backlog : 5) < 0) {
        close(server->sockfd);
        server->sockfd = -1;
        return XG_ERR;
    }
    
    return XG_OK;
}

/**
 * @brief 停止UDS服务器
 */
void xg_uds_server_stop(xg_uds_server_t *server)
{
    if (server) {
        if (server->sockfd >= 0) {
            close(server->sockfd);
            server->sockfd = -1;
        }
        unlink(server->socket_path);
    }
}

/**
 * @brief 销毁UDS服务器
 */
void xg_uds_server_destroy(xg_uds_server_t *server)
{
    if (server) {
        xg_uds_server_stop(server);
        free(server);
    }
}

/**
 * @brief 接受客户端连接
 */
int xg_uds_server_accept(xg_uds_server_t *server)
{
    if (!server || server->sockfd < 0) {
        return -1;
    }
    
    struct sockaddr_un client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(server->sockfd, (struct sockaddr*)&client_addr, &client_len);
    return client_fd;
}

/* 接收客户端消息(类似客户端recv) */
int xg_uds_recv(int fd, uint8_t *type, uint16_t *cmd, void *data, uint32_t *data_len, int timeout_ms)
{
    if (timeout_ms > 0) {
        fd_set rfds;
        struct timeval tv;
        
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        
        tv.tv_sec = timeout_ms / 1000;
        tv.tv_usec = (timeout_ms % 1000) * 1000;
        
        int ret = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) {
            return XG_ERR_TIMEOUT;
        }
    }
    
    xg_uds_header_t header;
    ssize_t total = sizeof(header);
    ssize_t received = 0;
    uint8_t *buf = (uint8_t*)&header;
    
    while (received < total) {
        ssize_t n = recv(fd, buf + received, total - received, 0);
        if (n <= 0) {
            if (n == 0) return XG_ERR;
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        received += n;
    }
    
    uint32_t magic = ntohl(header.magic);
    if (magic != XG_UDS_MAGIC) {
        return XG_ERR;
    }
    
    if (type) *type = header.type;
    if (cmd) *cmd = ntohs(header.cmd);
    
    uint32_t len = ntohl(header.length);
    if (data_len) *data_len = len;
    
    if (data && len > 0) {
        if (data_len == NULL || len > *data_len) {
            return XG_ERR_NO_MEMORY;
        }
        
        total = len;
        received = 0;
        buf = (uint8_t*)data;
        
        while (received < total) {
            ssize_t n = recv(fd, buf + received, total - received, 0);
            if (n <= 0) {
                if (n == 0) return XG_ERR;
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            received += n;
        }
    }
    
    return XG_OK;
}

/* 发送响应给客户端 */
int xg_uds_send(int fd, uint8_t type, uint16_t cmd, const void *data, uint32_t data_len)
{
    xg_uds_header_t header;
    header.magic = htonl(XG_UDS_MAGIC);
    header.version = htons(XG_UDS_VERSION);
    header.type = type;
    header.cmd = htons(cmd);
    header.length = htonl(data_len);
    header.seq = 0;
    header.reserved = 0;
    
    ssize_t total = sizeof(header);
    ssize_t sent = 0;
    const uint8_t *buf = (const uint8_t*)&header;
    
    while (sent < total) {
        ssize_t n = send(fd, buf + sent, total - sent, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            return XG_ERR_IO;
        }
        sent += n;
    }
    
    if (data && data_len > 0) {
        buf = (const uint8_t*)data;
        total = data_len;
        sent = 0;
        
        while (sent < total) {
            ssize_t n = send(fd, buf + sent, total - sent, 0);
            if (n < 0) {
                if (errno == EINTR) continue;
                return XG_ERR_IO;
            }
            sent += n;
        }
    }
    
    return XG_OK;
}
