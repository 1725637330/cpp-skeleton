#pragma once

#include <mysql.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "app/config.hpp"

namespace app {

struct User {
    long long id{};
    std::string name;
    std::string email;
    std::string created_at;
};

/// email 撞唯一索引时抛出，路由层据此返回 409。
class DuplicateEmail : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// 一个 MySQL 连接。所有 SQL 都走预处理语句，不做字符串拼接。
class Database {
public:
    explicit Database(const DbConfig& cfg);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    /// 建库建表（幂等），启动时调一次。
    void ensure_schema();

    std::vector<User> list_users();
    std::optional<User> get_user(long long id);
    long long create_user(const std::string& name, const std::string& email);
    bool update_user(long long id, const std::string& name, const std::string& email);
    bool delete_user(long long id);

private:
    MYSQL* conn_{nullptr};
};

}  // namespace app