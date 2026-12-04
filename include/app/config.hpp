#pragma once

#include <string>

namespace app {

/// 数据库连接参数，可从环境变量覆盖。
struct DbConfig {
    std::string host{"127.0.0.1"};
    int port{3306};
    std::string user{"root"};
    std::string password{"123456"};
    std::string database{"cpp_demo"};

    /// 读取 DB_HOST / DB_PORT / DB_USER / DB_PASSWORD / DB_NAME
    static DbConfig from_env();
};

}  // namespace app