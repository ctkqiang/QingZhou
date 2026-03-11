#pragma once

#ifndef QINGZHOU_H
#define QINGZHOU_H

#include <stddef.h>

typedef struct qz_ctx qz_ctx_t;

typedef void (*qz_handler_t)(qz_ctx_t *ctx);

typedef struct qz_server qz_server_t;

qz_server_t* qz_server_new(int port);

qz_server_t* qz_server_new_secure(int port, const unsigned char *key, size_t key_len);

void qz_get(qz_server_t *srv, const char *path, qz_handler_t handler);
void qz_post(qz_server_t *srv, const char *path, qz_handler_t handler);
void qz_put(qz_server_t *srv, const char *path, qz_handler_t handler);
void qz_delete(qz_server_t *srv, const char *path, qz_handler_t handler);
void qz_options(qz_server_t *srv, const char *path, qz_handler_t handler);

void qz_use(qz_server_t *srv, qz_handler_t middleware);

void qz_start(qz_server_t *srv);

const char* qz_path_param(qz_ctx_t *ctx, const char *name);
const char* qz_query_param(qz_ctx_t *ctx, const char *name);
const char* qz_header(qz_ctx_t *ctx, const char *name);
const char* qz_body(qz_ctx_t *ctx);
size_t      qz_body_len(qz_ctx_t *ctx);

void qz_json(qz_ctx_t *ctx, int status, const char *json);

void qz_status(qz_ctx_t *ctx, int status);

void qz_jwt_auth(qz_ctx_t *ctx);

void qz_health_handler(qz_ctx_t *ctx);

#endif
