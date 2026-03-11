idf_component_register(
    SRCS "src/core.c"
         "src/router.c"
         "src/server.c"
         "src/auth.c"
         "src/crypto.c"
         "src/log.c"
         "src/swagger.c"
         "src/health.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_http_server mbedtls cjson esp_timer
)