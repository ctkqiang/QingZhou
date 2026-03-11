# 轻舟 (QingZhou)

轻舟是一个为 ESP32 (ESP-IDF) 设计的轻量级、类 Gin 的 REST API 框架，具有内置 JWT、可选的端点加密、自动 OpenAPI 生成和中文日志功能。

## 特性

- **核心 API**：提供简洁易用的 API，类似于 Gin 框架
- **路由系统**：使用基数树（radix tree）实现高效的路由匹配，支持路径参数
- **中间件支持**：支持全局中间件，如 JWT 认证
- **安全模式**：支持所有端点的自动加密
- **内置端点**：包括健康检查和 OpenAPI 文档
- **中文日志**：提供友好的中文日志输出
- **IPv6 支持**：默认使用 IPv6

## 安装

将轻舟框架作为 ESP-IDF 组件添加到您的项目中：

1. 克隆仓库到您的项目的 `components` 目录：
   ```bash
   git clone https://github.com/yourusername/qingzhou.git components/qingzhou
   ```

2. 在您的项目的 `CMakeLists.txt` 中添加依赖：
   ```cmake
   idf_component_register(
       # ...
       REQUIRES qingzhou
   )
   ```

## 使用示例

### 基本用法

```c
#include "qingzhou.h"

// 处理函数
void hello_handler(qz_ctx_t *ctx) {
    qz_json(ctx, 200, "{\"message\": \"Hello, World!\"}");
}

// 带参数的处理函数
void user_handler(qz_ctx_t *ctx) {
    const char *id = qz_path_param(ctx, "id");
    char response[128];
    snprintf(response, sizeof(response), "{\"user_id\": \"%s\"}", id);
    qz_json(ctx, 200, response);
}

void app_main() {
    // 创建服务器
    qz_server_t *srv = qz_server_new(62000);
    if (!srv) {
        return;
    }
    
    // 注册路由
    qz_get(srv, "/", hello_handler);
    qz_get(srv, "/users/:id", user_handler);
    qz_post(srv, "/users", hello_handler);
    
    // 注册中间件
    qz_use(srv, qz_jwt_auth);
    
    // 启动服务器
    qz_start(srv);
}
```

### 安全模式

```c
#include "qingzhou.h"

// 处理函数
void secure_handler(qz_ctx_t *ctx) {
    qz_json(ctx, 200, "{\"message\": \"Secure endpoint!\"}");
}

void app_main() {
    // 加密密钥
    const unsigned char key[] = "your-secret-key-here";
    
    // 创建安全服务器
    qz_server_t *srv = qz_server_new_secure(62000, key, sizeof(key) - 1);
    if (!srv) {
        return;
    }
    
    // 注册路由
    qz_get(srv, "/secure", secure_handler);
    
    // 启动服务器
    qz_start(srv);
}
```

## API 参考

### 服务器创建

- `qz_server_new(port)`：创建 HTTP 服务器
- `qz_server_new_secure(port, key, key_len)`：创建安全服务器，所有端点都会被加密

### 路由注册

- `qz_get(server, path, handler)`：注册 GET 路由
- `qz_post(server, path, handler)`：注册 POST 路由
- `qz_put(server, path, handler)`：注册 PUT 路由
- `qz_delete(server, path, handler)`：注册 DELETE 路由
- `qz_options(server, path, handler)`：注册 OPTIONS 路由

### 中间件

- `qz_use(server, handler)`：添加全局中间件
- `qz_jwt_auth`：JWT 认证中间件

### 上下文辅助函数

- `qz_path_param(ctx, name)`：获取路径参数
- `qz_query_param(ctx, name)`：获取查询参数
- `qz_header(ctx, name)`：获取请求头部
- `qz_body(ctx)`：获取请求体
- `qz_body_len(ctx)`：获取请求体长度

### 响应函数

- `qz_json(ctx, status, json_string)`：发送 JSON 响应
- `qz_status(ctx, status)`：发送空响应

### 其他

- `qz_set_jwt_secret(secret)`：设置 JWT 密钥
- `qz_start(server)`：启动服务器（阻塞）

## 内置端点

- `GET /health`：返回服务器状态和运行时间
- `GET /swagger.json`：返回 OpenAPI 3.0 文档

## 注意事项

- 轻舟框架需要 ESP-IDF v4.4 或更高版本
- 安全模式使用 AES-256-GCM 加密，需要 mbedTLS 支持
- JWT 验证需要设置密钥，使用 HMAC-SHA256 算法
- 框架默认使用 IPv6，端口为 62000

## 许可证

MIT
