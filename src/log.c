#include "../include/qingzhou.h"
#include <stdio.h>
#include <stdarg.h>

typedef enum {
    QZ_LOG_LEVEL_DEBUG,
    QZ_LOG_LEVEL_INFO,
    QZ_LOG_LEVEL_WARN,
    QZ_LOG_LEVEL_ERROR
} qz_log_level_t;

static qz_log_level_t g_log_level = QZ_LOG_LEVEL_INFO;

void qz_log_set_level(qz_log_level_t level) {
    g_log_level = level;
}

static void qz_log(qz_log_level_t level, const char *tag, const char *fmt, va_list args) {
    if (level < g_log_level) {
        return;
    }
    const char *level_str;
    switch (level) {
        case QZ_LOG_LEVEL_DEBUG:
            level_str = "调试";
            break;
        case QZ_LOG_LEVEL_INFO:
            level_str = "信息";
            break;
        case QZ_LOG_LEVEL_WARN:
            level_str = "警告";
            break;
        case QZ_LOG_LEVEL_ERROR:
            level_str = "错误";
            break;
        default:
            level_str = "未知";
            break;
    }
    printf("[%s] %s: ", level_str, tag);
    vprintf(fmt, args);
    printf("\n");
}

void qz_log_debug(const char *tag, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    qz_log(QZ_LOG_LEVEL_DEBUG, tag, fmt, args);
    va_end(args);
}

void qz_log_info(const char *tag, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    qz_log(QZ_LOG_LEVEL_INFO, tag, fmt, args);
    va_end(args);
}

void qz_log_warn(const char *tag, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    qz_log(QZ_LOG_LEVEL_WARN, tag, fmt, args);
    va_end(args);
}

void qz_log_error(const char *tag, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    qz_log(QZ_LOG_LEVEL_ERROR, tag, fmt, args);
    va_end(args);
}

void qz_log_startup(qz_server_t *srv) {
    qz_log_info("轻舟", "服务器启动在端口 %d (IPv6)", srv->port);
    qz_log_info("轻舟", "已注册路由：");
    qz_route_t *route = srv->routes;
    while (route) {
        qz_log_info("轻舟", "    %-6s %s", route->method, route->path);
        route = route->next;
    }
    qz_log_info("轻舟", "    %-6s /health", "GET");
    qz_log_info("轻舟", "    %-6s /swagger.json", "GET");
    if (srv->middlewares) {
        qz_log_info("轻舟", "JWT 中间件已启用");
    }
    if (srv->secure_mode) {
        qz_log_info("轻舟", "所有端点通信将自动加密");
    }
}
