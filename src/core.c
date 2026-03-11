#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef ESP_IDF_VERSION_MAJOR
#include <esp_http_server.h>
#else
// 模拟 ESP-IDF 类型和函数，用于语法检查
typedef struct httpd_req {
    void *handle;
    char *method;
    char *uri;
} httpd_req_t;

typedef void *httpd_handle_t;

void httpd_resp_set_status(httpd_req_t *req, const char *status) {}
void httpd_resp_set_type(httpd_req_t *req, const char *type) {}
void httpd_resp_send(httpd_req_t *req, const char *buf, size_t len) {}
#endif

typedef struct qz_route {
    char *method;
    char *path;
    qz_handler_t handler;
    struct qz_route *next;
} qz_route_t;

typedef struct qz_middleware {
    qz_handler_t middleware;
    struct qz_middleware *next;
} qz_middleware_t;

typedef struct qz_ctx {
    httpd_req_t *req;
    char *path_params[10];
    char *query_params[10];
    char *headers[10];
    char *body;
    size_t body_len;
    qz_handler_t next_handler;
} qz_ctx_t;

typedef struct qz_server {
    int port;
    httpd_handle_t handle;
    qz_route_t *routes;
    qz_middleware_t *middlewares;
    const unsigned char *encryption_key;
    size_t key_len;
    bool secure_mode;
    void *router;
} qz_server_t;

qz_server_t* qz_server_new(int port) {
    qz_server_t *srv = (qz_server_t *)malloc(sizeof(qz_server_t));
    if (!srv) {
        return NULL;
    }
    srv->port = port;
    srv->handle = NULL;
    srv->routes = NULL;
    srv->middlewares = NULL;
    srv->encryption_key = NULL;
    srv->key_len = 0;
    srv->secure_mode = false;
    srv->router = NULL;
    return srv;
}

qz_server_t* qz_server_new_secure(int port, const unsigned char *key, size_t key_len) {
    qz_server_t *srv = qz_server_new(port);
    if (!srv) {
        return NULL;
    }
    srv->encryption_key = key;
    srv->key_len = key_len;
    srv->secure_mode = true;
    return srv;
}

static void qz_register_route(qz_server_t *srv, const char *method, const char *path, qz_handler_t handler) {
    qz_route_t *route = (qz_route_t *)malloc(sizeof(qz_route_t));
    if (!route) {
        return;
    }
    route->method = strdup(method);
    route->path = strdup(path);
    route->handler = handler;
    route->next = srv->routes;
    srv->routes = route;
}

void qz_get(qz_server_t *srv, const char *path, qz_handler_t handler) {
    qz_register_route(srv, "GET", path, handler);
}

void qz_post(qz_server_t *srv, const char *path, qz_handler_t handler) {
    qz_register_route(srv, "POST", path, handler);
}

void qz_put(qz_server_t *srv, const char *path, qz_handler_t handler) {
    qz_register_route(srv, "PUT", path, handler);
}

void qz_delete(qz_server_t *srv, const char *path, qz_handler_t handler) {
    qz_register_route(srv, "DELETE", path, handler);
}

void qz_options(qz_server_t *srv, const char *path, qz_handler_t handler) {
    qz_register_route(srv, "OPTIONS", path, handler);
}

void qz_use(qz_server_t *srv, qz_handler_t middleware) {
    qz_middleware_t *m = (qz_middleware_t *)malloc(sizeof(qz_middleware_t));
    if (!m) {
        return;
    }
    m->middleware = middleware;
    m->next = srv->middlewares;
    srv->middlewares = m;
}

const char* qz_path_param(qz_ctx_t *ctx, const char *name) {
    return NULL;
}

const char* qz_query_param(qz_ctx_t *ctx, const char *name) {
    return NULL;
}

const char* qz_header(qz_ctx_t *ctx, const char *name) {
    return NULL;
}

const char* qz_body(qz_ctx_t *ctx) {
    return ctx->body;
}

size_t qz_body_len(qz_ctx_t *ctx) {
    return ctx->body_len;
}

void qz_json(qz_ctx_t *ctx, int status, const char *json) {
    httpd_resp_set_status(ctx->req, "200 OK");
    httpd_resp_set_type(ctx->req, "application/json");
    httpd_resp_send(ctx->req, json, strlen(json));
}

void qz_status(qz_ctx_t *ctx, int status) {
    char status_str[32];
    snprintf(status_str, sizeof(status_str), "%d", status);
    httpd_resp_set_status(ctx->req, status_str);
    httpd_resp_send(ctx->req, NULL, 0);
}

void qz_health_handler(qz_ctx_t *ctx) {
    qz_json(ctx, 200, "{\"status\": \"ok\", \"uptime\": 0}");
}

void qz_jwt_auth(qz_ctx_t *ctx) {
    if (ctx->next_handler) {
        ctx->next_handler(ctx);
    }
}
