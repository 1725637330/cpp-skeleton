# cpp_skeleton

C++ 后端骨架：CMake + Ninja + cpp-httplib + nlohmann/json + spdlog + GoogleTest。

## 依赖（Ubuntu）

```bash
sudo apt install -y build-essential ninja-build cmake \
                    libcpp-httplib-dev nlohmann-json3-dev \
                    libspdlog-dev libgtest-dev
```

## 构建

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

## 运行

```bash
./build/cpp_skeleton            # 默认 0.0.0.0:8080
PORT=9090 ./build/cpp_skeleton  # 改端口
LOG_LEVEL=debug ./build/cpp_skeleton
```

## 接口

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/health` | 健康检查 |
| GET | `/api/hello?name=xxx` | 返回问候语 |
| GET | `/api/sum?a=1&b=2` | 求和 |
| POST | `/api/echo` | 原样回显请求体 |

```bash
curl -s localhost:8080/health
curl -s 'localhost:8080/api/hello?name=baozai'
curl -s 'localhost:8080/api/sum?a=1&b=2'
curl -s -X POST -d 'hello' localhost:8080/api/echo
```

## 测试

```bash
ctest --test-dir build --output-on-failure
```

## 内存检查

```bash
cmake -S . -B build-asan -G Ninja -DENABLE_ASAN=ON
cmake --build build-asan -j
./build-asan/cpp_skeleton
```