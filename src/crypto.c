#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>

#ifdef MBEDTLS_CONFIG_FILE
#include <mbedtls/aes.h>
#include <mbedtls/gcm.h>
#else
// 模拟 mbedTLS 类型和函数，用于语法检查
typedef struct mbedtls_gcm_context {
    void *dummy;
} mbedtls_gcm_context;

#define MBEDTLS_CIPHER_ID_AES 0
#define MBEDTLS_GCM_ENCRYPT 0

void mbedtls_gcm_init(mbedtls_gcm_context *ctx) {}
int mbedtls_gcm_setkey(mbedtls_gcm_context *ctx, int cipher, const unsigned char *key, size_t keybits) { return 0; }
int mbedtls_gcm_crypt_and_tag(mbedtls_gcm_context *ctx, int mode, size_t length, const unsigned char *iv, size_t iv_len, const unsigned char *add, size_t add_len, const unsigned char *input, unsigned char *output, size_t tag_len, unsigned char *tag) { return 0; }
int mbedtls_gcm_auth_decrypt(mbedtls_gcm_context *ctx, size_t length, const unsigned char *iv, size_t iv_len, const unsigned char *add, size_t add_len, const unsigned char *tag, size_t tag_len, const unsigned char *input, unsigned char *output) { return 0; }
void mbedtls_gcm_free(mbedtls_gcm_context *ctx) {}
#endif

int qz_crypto_encrypt(const unsigned char *key, size_t key_len, const unsigned char *plaintext, size_t plaintext_len, unsigned char *ciphertext, size_t *ciphertext_len) {
    mbedtls_gcm_context ctx;
    int ret;
    unsigned char iv[12];
    unsigned char tag[16];
    mbedtls_gcm_init(&ctx);
    ret = mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key, key_len * 8);
    if (ret != 0) {
        mbedtls_gcm_free(&ctx);
        return ret;
    }
    for (int i = 0; i < 12; i++) {
        iv[i] = (unsigned char)rand();
    }
    ret = mbedtls_gcm_crypt_and_tag(&ctx, MBEDTLS_GCM_ENCRYPT, plaintext_len, iv, 12, NULL, 0, plaintext, ciphertext + 12, 16, tag);
    if (ret != 0) {
        mbedtls_gcm_free(&ctx);
        return ret;
    }
    memcpy(ciphertext, iv, 12);
    memcpy(ciphertext + 12 + plaintext_len, tag, 16);
    *ciphertext_len = 12 + plaintext_len + 16;
    mbedtls_gcm_free(&ctx);
    return 0;
}

int qz_crypto_decrypt(const unsigned char *key, size_t key_len, const unsigned char *ciphertext, size_t ciphertext_len, unsigned char *plaintext, size_t *plaintext_len) {
    mbedtls_gcm_context ctx;
    int ret;
    unsigned char iv[12];
    unsigned char tag[16];
    size_t plaintext_size = ciphertext_len - 12 - 16;
    if (ciphertext_len < 12 + 16) {
        return -1;
    }
    mbedtls_gcm_init(&ctx);
    ret = mbedtls_gcm_setkey(&ctx, MBEDTLS_CIPHER_ID_AES, key, key_len * 8);
    if (ret != 0) {
        mbedtls_gcm_free(&ctx);
        return ret;
    }
    memcpy(iv, ciphertext, 12);
    memcpy(tag, ciphertext + 12 + plaintext_size, 16);
    ret = mbedtls_gcm_auth_decrypt(&ctx, plaintext_size, iv, 12, NULL, 0, tag, 16, ciphertext + 12, plaintext);
    if (ret != 0) {
        mbedtls_gcm_free(&ctx);
        return ret;
    }
    *plaintext_len = plaintext_size;
    mbedtls_gcm_free(&ctx);
    return 0;
}

int qz_crypto_serialize_request(const char *method, const char *path, const char *headers, const char *body, unsigned char *buffer, size_t *buffer_len) {
    size_t method_len = strlen(method);
    size_t path_len = strlen(path);
    size_t headers_len = headers ? strlen(headers) : 0;
    size_t body_len = body ? strlen(body) : 0;
    if (method_len > 255 || path_len > 65535 || headers_len > 65535 || body_len > 65535) {
        return -1;
    }
    size_t offset = 0;
    buffer[offset++] = (unsigned char)method_len;
    memcpy(buffer + offset, method, method_len);
    offset += method_len;
    buffer[offset++] = (unsigned char)(path_len >> 8);
    buffer[offset++] = (unsigned char)(path_len & 0xFF);
    memcpy(buffer + offset, path, path_len);
    offset += path_len;
    buffer[offset++] = (unsigned char)(headers_len >> 8);
    buffer[offset++] = (unsigned char)(headers_len & 0xFF);
    if (headers) {
        memcpy(buffer + offset, headers, headers_len);
        offset += headers_len;
    }
    buffer[offset++] = (unsigned char)(body_len >> 8);
    buffer[offset++] = (unsigned char)(body_len & 0xFF);
    if (body) {
        memcpy(buffer + offset, body, body_len);
        offset += body_len;
    }
    *buffer_len = offset;
    return 0;
}

int qz_crypto_deserialize_request(const unsigned char *buffer, size_t buffer_len, char **method, char **path, char **headers, char **body) {
    size_t offset = 0;
    if (offset >= buffer_len) {
        return -1;
    }
    size_t method_len = buffer[offset++];
    if (offset + method_len > buffer_len) {
        return -1;
    }
    *method = (char *)malloc(method_len + 1);
    if (!*method) {
        return -1;
    }
    memcpy(*method, buffer + offset, method_len);
    (*method)[method_len] = '\0';
    offset += method_len;
    if (offset + 1 >= buffer_len) {
        free(*method);
        return -1;
    }
    size_t path_len = (buffer[offset++] << 8) | buffer[offset++];
    if (offset + path_len > buffer_len) {
        free(*method);
        return -1;
    }
    *path = (char *)malloc(path_len + 1);
    if (!*path) {
        free(*method);
        return -1;
    }
    memcpy(*path, buffer + offset, path_len);
    (*path)[path_len] = '\0';
    offset += path_len;
    if (offset + 1 >= buffer_len) {
        free(*method);
        free(*path);
        return -1;
    }
    size_t headers_len = (buffer[offset++] << 8) | buffer[offset++];
    if (headers_len > 0) {
        if (offset + headers_len > buffer_len) {
            free(*method);
            free(*path);
            return -1;
        }
        *headers = (char *)malloc(headers_len + 1);
        if (!*headers) {
            free(*method);
            free(*path);
            return -1;
        }
        memcpy(*headers, buffer + offset, headers_len);
        (*headers)[headers_len] = '\0';
        offset += headers_len;
    } else {
        *headers = NULL;
    }
    if (offset + 1 >= buffer_len) {
        free(*method);
        free(*path);
        if (*headers) {
            free(*headers);
        }
        return -1;
    }
    size_t body_len = (buffer[offset++] << 8) | buffer[offset++];
    if (body_len > 0) {
        if (offset + body_len > buffer_len) {
            free(*method);
            free(*path);
            if (*headers) {
                free(*headers);
            }
            return -1;
        }
        *body = (char *)malloc(body_len + 1);
        if (!*body) {
            free(*method);
            free(*path);
            if (*headers) {
                free(*headers);
            }
            return -1;
        }
        memcpy(*body, buffer + offset, body_len);
        (*body)[body_len] = '\0';
        offset += body_len;
    } else {
        *body = NULL;
    }
    return 0;
}
