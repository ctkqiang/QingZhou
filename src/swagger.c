#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>
#include <cjson/cJSON.h>

static char* qz_swagger_convert_path(const char *path) {
    char *converted = strdup(path);
    if (!converted) {
        return NULL;
    }
    char *p = converted;
    while (*p) {
        if (*p == ':') {
            *p = '{';
            char *end = p + 1;
            while (*end && *end != '/') {
                end++;
            }
            memmove(end + 1, end, strlen(end) + 1);
            *end = '}';
            p = end + 1;
        } else {
            p++;
        }
    }
    return converted;
}

static char* qz_swagger_generate(qz_server_t *srv) {
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return NULL;
    }
    cJSON_AddStringToObject(root, "openapi", "3.0.0");
    cJSON *info = cJSON_CreateObject();
    if (!info) {
        cJSON_Delete(root);
        return NULL;
    }
    cJSON_AddStringToObject(info, "title", "轻舟 API");
    cJSON_AddStringToObject(info, "version", "1.0.0");
    cJSON_AddItemToObject(root, "info", info);
    cJSON *servers = cJSON_CreateArray();
    if (!servers) {
        cJSON_Delete(root);
        return NULL;
    }
    cJSON *server = cJSON_CreateObject();
    if (!server) {
        cJSON_Delete(servers);
        cJSON_Delete(root);
        return NULL;
    }
    char url[64];
    snprintf(url, sizeof(url), "http://localhost:%d", srv->port);
    cJSON_AddStringToObject(server, "url", url);
    cJSON_AddItemToArray(servers, server);
    cJSON_AddItemToObject(root, "servers", servers);
    cJSON *paths = cJSON_CreateObject();
    if (!paths) {
        cJSON_Delete(root);
        return NULL;
    }
    qz_route_t *route = srv->routes;
    while (route) {
        char *converted_path = qz_swagger_convert_path(route->path);
        if (!converted_path) {
            route = route->next;
            continue;
        }
        cJSON *path_obj = cJSON_GetObjectItem(paths, converted_path);
        if (!path_obj) {
            path_obj = cJSON_CreateObject();
            if (!path_obj) {
                free(converted_path);
                route = route->next;
                continue;
            }
            cJSON_AddItemToObject(paths, converted_path, path_obj);
        }
        cJSON *method_obj = cJSON_CreateObject();
        if (!method_obj) {
            free(converted_path);
            route = route->next;
            continue;
        }
        cJSON_AddStringToObject(method_obj, "summary", "No description");
        cJSON *responses = cJSON_CreateObject();
        if (!responses) {
            cJSON_Delete(method_obj);
            free(converted_path);
            route = route->next;
            continue;
        }
        cJSON *response_200 = cJSON_CreateObject();
        if (!response_200) {
            cJSON_Delete(responses);
            cJSON_Delete(method_obj);
            free(converted_path);
            route = route->next;
            continue;
        }
        cJSON_AddStringToObject(response_200, "description", "OK");
        cJSON_AddItemToObject(responses, "200", response_200);
        cJSON_AddItemToObject(method_obj, "responses", responses);
        cJSON_AddItemToObject(path_obj, route->method, method_obj);
        free(converted_path);
        route = route->next;
    }
    cJSON *health_path = cJSON_CreateObject();
    if (health_path) {
        cJSON *health_get = cJSON_CreateObject();
        if (health_get) {
            cJSON_AddStringToObject(health_get, "summary", "健康检查");
            cJSON *health_responses = cJSON_CreateObject();
            if (health_responses) {
                cJSON *health_response_200 = cJSON_CreateObject();
                if (health_response_200) {
                    cJSON_AddStringToObject(health_response_200, "description", "OK");
                    cJSON_AddItemToObject(health_responses, "200", health_response_200);
                }
                cJSON_AddItemToObject(health_get, "responses", health_responses);
            }
            cJSON_AddItemToObject(health_path, "get", health_get);
        }
        cJSON_AddItemToObject(paths, "/health", health_path);
    }
    cJSON *swagger_path = cJSON_CreateObject();
    if (swagger_path) {
        cJSON *swagger_get = cJSON_CreateObject();
        if (swagger_get) {
            cJSON_AddStringToObject(swagger_get, "summary", "OpenAPI 文档");
            cJSON *swagger_responses = cJSON_CreateObject();
            if (swagger_responses) {
                cJSON *swagger_response_200 = cJSON_CreateObject();
                if (swagger_response_200) {
                    cJSON_AddStringToObject(swagger_response_200, "description", "OK");
                    cJSON_AddItemToObject(swagger_responses, "200", swagger_response_200);
                }
                cJSON_AddItemToObject(swagger_get, "responses", swagger_responses);
            }
            cJSON_AddItemToObject(swagger_path, "get", swagger_get);
        }
        cJSON_AddItemToObject(paths, "/swagger.json", swagger_path);
    }
    cJSON_AddItemToObject(root, "paths", paths);
    char *json = cJSON_Print(root);
    cJSON_Delete(root);
    return json;
}

void qz_swagger_handler(qz_ctx_t *ctx) {
    qz_server_t *srv = (qz_server_t *)httpd_get_global_user_ctx(ctx->req->handle);
    if (!srv) {
        qz_status(ctx, 500);
        return;
    }
    char *json = qz_swagger_generate(srv);
    if (!json) {
        qz_status(ctx, 500);
        return;
    }
    qz_json(ctx, 200, json);
    free(json);
}
