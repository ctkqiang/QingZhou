#include "../include/qingzhou.h"
#include <stdio.h>

void hello_handler(qz_ctx_t *ctx) {
    qz_json(ctx, 200, "{\"message\": \"Hello, World!\"}");
}

void log_middleware(qz_ctx_t *ctx) {
    printf("[LOG] Request received\n");
}

int main() {
    qz_server_t *srv = qz_server_new(8081);
    if (!srv) {
        printf("Failed to create server\n");
        return 1;
    }
    qz_use(srv, log_middleware);
    qz_get(srv, "/", hello_handler);
    qz_get(srv, "/hello", hello_handler);
    printf("Server starting on port 8081...\n");
    printf("Visit http://localhost:8081/health for health check\n");
    printf("Visit http://localhost:8081/ for Hello World\n");
    printf("Press Ctrl+C to exit\n");
    qz_start(srv);
    return 0;
}
