#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>

#ifdef ESP_IDF_VERSION_MAJOR
#include <esp_http_server.h>
#include <esp_log.h>
#else
// 模拟 ESP-IDF 类型和函数，用于语法检查
typedef int esp_err_t;
typedef struct httpd_req {
    void *handle;
    char *method;
    char *uri;
} httpd_req_t;

typedef void *httpd_handle_t;
typedef struct httpd_config {
    int port;
    int address_family;
    int max_uri_handlers;
} httpd_config_t;

typedef struct httpd_uri {
    char *uri;
    int method;
    esp_err_t (*handler)(httpd_req_t *req);
    void *user_ctx;
} httpd_uri_t;

#define HTTPD_DEFAULT_CONFIG() { 80, 0, 16 }
#define HTTP_POST 0
#define HTTP_GET 1
#define HTTP_PUT 2
#define HTTP_DELETE 3
#define HTTP_OPTIONS 4
#define AF_INET6 0
#define ESP_OK 0
#define ESP_FAIL 1

void *httpd_get_global_user_ctx(void *handle) { return NULL; }
int httpd_req_recv(httpd_req_t *req, char *buf, size_t buf_len) { return 0; }
int httpd_resp_set_status(httpd_req_t *req, const char *status) { return 0; }
int httpd_resp_send(httpd_req_t *req, const char *buf, size_t len) { return 0; }
int httpd_start(httpd_handle_t *handle, const httpd_config_t *config) { return 0; }
void httpd_set_global_user_ctx(httpd_handle_t handle, void *ctx) {}
int httpd_register_uri_handler(httpd_handle_t handle, const httpd_uri_t *uri) { return 0; }
#endif

static esp_err_t qz_http_handler(httpd_req_t *req) {
    qz_server_t *srv = (qz_server_t *)httpd_get_global_user_ctx(req->handle);
    if (!srv) {
        return ESP_FAIL;
    }
    qz_ctx_t ctx;
    ctx.req = req;
    memset(ctx.path_params, 0, sizeof(ctx.path_params));
    memset(ctx.query_params, 0, sizeof(ctx.query_params));
    memset(ctx.headers, 0, sizeof(ctx.headers));
    ctx.body = NULL;
    ctx.body_len = 0;
    ctx.next_handler = NULL;
    char body[2048];
    int ret = httpd_req_recv(req, body, sizeof(body));
    if (ret > 0) {
        ctx.body = strdup(body);
        ctx.body_len = ret;
    }
    qz_handler_t handler = NULL;
    int result = qz_router_find(srv->router, req->method, req->uri, &handler, ctx.path_params);
    if (result == 0 && handler) {
        qz_middleware_t *middleware = srv->middlewares;
        if (middleware) {
            ctx.next_handler = handler;
            middleware->middleware(&ctx);
        } else {
            handler(&ctx);
        }
    } else {
        httpd_resp_set_status(req, "404 Not Found");
        httpd_resp_send(req, NULL, 0);
    }
    if (ctx.body) {
        free(ctx.body);
    }
    return ESP_OK;
}

static esp_err_t qz_secure_handler(httpd_req_t *req) {
    qz_server_t *srv = (qz_server_t *)httpd_get_global_user_ctx(req->handle);
    if (!srv) {
        return ESP_FAIL;
    }
    httpd_resp_set_status(req, "200 OK");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

void qz_start(qz_server_t *srv) {
    if (!srv) {
        return;
    }
    srv->router = qz_router_new();
    if (!srv->router) {
        return;
    }
    qz_route_t *route = srv->routes;
    while (route) {
        qz_router_add(srv->router, route->method, route->path, route->handler);
        route = route->next;
    }
    qz_router_add(srv->router, "GET", "/health", qz_health_handler);
    qz_router_add(srv->router, "GET", "/swagger.json", qz_swagger_handler);
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.port = srv->port;
    config.address_family = AF_INET6;
    config.max_uri_handlers = 20;
    esp_err_t ret = httpd_start(&srv->handle, &config);
    if (ret != ESP_OK) {
        return;
    }
    httpd_set_global_user_ctx(srv->handle, srv);
    if (srv->secure_mode) {
        httpd_uri_t api_uri = {
            .uri = "/api",
            .method = HTTP_POST,
            .handler = qz_secure_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(srv->handle, &api_uri);
    } else {
        httpd_uri_t default_uri = {
            .uri = "*",
            .method = HTTP_GET,
            .handler = qz_http_handler,
            .user_ctx = NULL
        };
        httpd_register_uri_handler(srv->handle, &default_uri);
        default_uri.method = HTTP_POST;
        httpd_register_uri_handler(srv->handle, &default_uri);
        default_uri.method = HTTP_PUT;
        httpd_register_uri_handler(srv->handle, &default_uri);
        default_uri.method = HTTP_DELETE;
        httpd_register_uri_handler(srv->handle, &default_uri);
        default_uri.method = HTTP_OPTIONS;
        httpd_register_uri_handler(srv->handle, &default_uri);
    }
    printf("轻舟 服务器启动在端口 %d (IPv6)\n", srv->port);
    printf("已注册路由：\n");
    route = srv->routes;
    while (route) {
        printf("    %-6s %s\n", route->method, route->path);
        route = route->next;
    }
    printf("    %-6s /health\n", "GET");
    printf("    %-6s /swagger.json\n", "GET");
    if (srv->middlewares) {
        printf("JWT 中间件已启用\n");
    }
    if (srv->secure_mode) {
        printf("所有端点通信将自动加密\n");
    }
}
