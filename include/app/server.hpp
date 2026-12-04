#pragma once

#include <string>

namespace app {

class Database;

/// 启动 HTTP 服务，阻塞直到进程退出。
void run_server(int port, const std::string& host, Database& db);

}  // namespace app