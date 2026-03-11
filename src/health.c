#include "../include/qingzhou.h"
#include <esp_timer.h>
#include <stdio.h>
#include <stdlib.h>

static int64_t g_start_time = 0;

void qz_health_set_start_time() {
    g_start_time = esp_timer_get_time();
}

static int qz_health_get_uptime() {
    if (g_start_time == 0) {
        qz_health_set_start_time();
    }
    int64_t current_time = esp_timer_get_time();
    int64_t uptime_us = current_time - g_start_time;
    return (int)(uptime_us / 1000000);
}

void qz_health_handler(qz_ctx_t *ctx) {
    int uptime = qz_health_get_uptime();
    char response[128];
    snprintf(response, sizeof(response), "{\"status\": \"ok\", \"uptime\": %d}", uptime);
    qz_json(ctx, 200, response);
}
