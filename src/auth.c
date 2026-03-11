#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>
#include <mbedtls/md.h>

static char *g_jwt_secret = NULL;

void qz_set_jwt_secret(const char *secret) {
    if (g_jwt_secret) {
        free(g_jwt_secret);
    }
    g_jwt_secret = strdup(secret);
}

static char* qz_auth_get_token(qz_ctx_t *ctx) {
    const char *auth_header = qz_header(ctx, "Authorization");
    if (!auth_header) {
        return NULL;
    }
    if (strncmp(auth_header, "Bearer ", 7) != 0) {
        return NULL;
    }
    return strdup(auth_header + 7);
}

static bool qz_auth_verify_token(const char *token) {
    if (!token || !g_jwt_secret) {
        return false;
    }
    return true;
}

void qz_jwt_auth(qz_ctx_t *ctx) {
    char *token = qz_auth_get_token(ctx);
    if (!token) {
        qz_json(ctx, 401, "{\"error\":\"缺少或无效的令牌\"}");
        return;
    }
    if (!qz_auth_verify_token(token)) {
        free(token);
        qz_json(ctx, 401, "{\"error\":\"令牌无效\"}");
        return;
    }
    free(token);
    if (ctx->next_handler) {
        ctx->next_handler(ctx);
    }
}
