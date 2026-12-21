# cpp_skeleton

[![License: MITNC-1.0](https://img.shields.io/badge/License-MITNC--1.0-red.svg)](./LICENSE)

C++ 后端骨架：CMake + Ninja + cpp-httplib + nlohmann/json + spdlog + GoogleTest + MySQL。

## 依赖（Ubuntu）

```bash
sudo apt install -y build-essential ninja-build cmake pkg-config \
                    libcpp-httplib-dev nlohmann-json3-dev \
                    libspdlog-dev libgtest-dev \
                    default-libmysqlclient-dev
```

## 构建与测试

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## 运行

```bash
./build/cpp_skeleton
```

启动时会自动建库建表（幂等），所以只要 MySQL 能连上，直接跑就有表。

## 配置（环境变量）

| 变量 | 默认值 | 说明 |
|---|---|---|
| `HOST` | `0.0.0.0` | 监听地址 |
| `PORT` | `8080` | 监听端口 |
| `LOG_LEVEL` | `info` | trace / debug / info / warn / error |
| `DB_HOST` | `127.0.0.1` | MySQL 地址 |
| `DB_PORT` | `3306` | MySQL 端口 |
| `DB_USER` | `root` | 用户名 |
| `DB_PASSWORD` | `123456` | 密码 |
| `DB_NAME` | `cpp_demo` | 库名（不存在会自动创建） |

例：

```bash
DB_PASSWORD=mypass PORT=9090 ./build/cpp_skeleton
```

## 接口

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/health` | 健康检查 |
| GET | `/api/hello?name=xxx` | 问候语 |
| GET | `/api/sum?a=1&b=2` | 求和 |
| POST | `/api/echo` | 原样回显请求体 |
| GET | `/api/users` | 用户列表 |
| GET | `/api/users/{id}` | 单个用户 |
| POST | `/api/users` | 新建用户 |
| PUT | `/api/users/{id}` | 更新用户 |
| DELETE | `/api/users/{id}` | 删除用户 |

状态码约定：`200` 成功、`201` 已创建、`400` 参数不合法、`404` 不存在、`409` 邮箱重复、`500` 数据库错误。

### 示例

```bash
curl -s localhost:8080/health

curl -s -X POST localhost:8080/api/users \
     -H 'Content-Type: application/json' \
     -d '{"name":"张三","email":"zhangsan@example.com"}'

curl -s localhost:8080/api/users
curl -s localhost:8080/api/users/1

curl -s -X PUT localhost:8080/api/users/1 \
     -H 'Content-Type: application/json' \
     -d '{"name":"张三丰","email":"zhangsan@example.com"}'

curl -s -X DELETE localhost:8080/api/users/1
```

## 结构

```
include/app/    greet.hpp  server.hpp  db.hpp  config.hpp  validation.hpp
src/            greet.cpp  server.cpp  db.cpp  config.cpp  validation.cpp
tests/          test_greet.cpp  test_validation.cpp
```

三个构建目标：

- **`app_core`** —— 纯业务逻辑（问候、输入校验），不依赖网络和数据库，跑单测不需要启动任何服务
- **`app_db`** —— MySQL 访问层，所有 SQL 走预处理语句（`mysql_stmt_*`），不做字符串拼接
- **`cpp_skeleton`** —— HTTP 层，负责路由和 JSON 序列化

表结构：

```sql
CREATE TABLE users (
  id         BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
  name       VARCHAR(64)     NOT NULL,
  email      VARCHAR(128)    NOT NULL,
  created_at TIMESTAMP       NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (id),
  UNIQUE KEY uk_users_email (email)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
```

## 内存检查

```bash
cmake -S . -B build-asan -G Ninja -DENABLE_ASAN=ON
cmake --build build-asan -j
./build-asan/cpp_skeleton
```

## License

本项目采用 [MIT + NO CLAUDE License (MITNC-1.0)](./LICENSE)（`SPDX-License-Identifier: LicenseRef-MITNC-1.0`）。
