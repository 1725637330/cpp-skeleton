#include "app/db.hpp"

#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace app {
namespace {

constexpr int kDuplicateEntry = 1062;

[[noreturn]] void throw_sql(const std::string& what, const char* detail) {
    throw std::runtime_error(what + ": " + (detail != nullptr ? detail : "unknown"));
}

/// 数据库名会拼进 DDL，先确认只含字母数字下划线，避免被注入。
bool is_safe_identifier(const std::string& name) {
    if (name.empty() || name.size() > 64) return false;
    for (const char c : name) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                        (c >= '0' && c <= '9') || c == '_';
        if (!ok) return false;
    }
    return true;
}

/// 预处理语句的 RAII 壳，防止漏掉 mysql_stmt_close。
class Statement {
public:
    Statement(MYSQL* conn, const std::string& sql) : stmt_(mysql_stmt_init(conn)) {
        if (stmt_ == nullptr) throw_sql("mysql_stmt_init 失败", mysql_error(conn));
        if (mysql_stmt_prepare(stmt_, sql.c_str(), static_cast<unsigned long>(sql.size())) != 0) {
            const std::string detail = mysql_stmt_error(stmt_);
            mysql_stmt_close(stmt_);
            throw_sql("SQL 预处理失败", detail.c_str());
        }
    }

    ~Statement() { mysql_stmt_close(stmt_); }

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    MYSQL_STMT* get() const { return stmt_; }

    void bind_params(MYSQL_BIND* binds) {
        if (mysql_stmt_bind_param(stmt_, binds) != 0) {
            throw_sql("绑定参数失败", mysql_stmt_error(stmt_));
        }
    }

    void execute() {
        if (mysql_stmt_execute(stmt_) == 0) return;
        if (mysql_stmt_errno(stmt_) == kDuplicateEntry) {
            throw DuplicateEmail("email 已存在");
        }
        throw_sql("SQL 执行失败", mysql_stmt_error(stmt_));
    }

private:
    MYSQL_STMT* stmt_;
};

void bind_text(MYSQL_BIND& bind, const std::string& value, unsigned long& length) {
    std::memset(&bind, 0, sizeof(bind));
    length = static_cast<unsigned long>(value.size());
    bind.buffer_type = MYSQL_TYPE_STRING;
    bind.buffer = const_cast<char*>(value.data());
    bind.buffer_length = length;
    bind.length = &length;
}

void bind_id(MYSQL_BIND& bind, long long& value) {
    std::memset(&bind, 0, sizeof(bind));
    bind.buffer_type = MYSQL_TYPE_LONGLONG;
    bind.buffer = &value;
    bind.is_unsigned = 0;
}

/// 固定四列结果缓冲区：id / name / email / created_at
struct RowBuffers {
    long long id{};
    char name[256]{};
    char email[256]{};
    char created[64]{};
    unsigned long name_len{};
    unsigned long email_len{};
    unsigned long created_len{};
    MYSQL_BIND binds[4]{};

    RowBuffers() {
        binds[0].buffer_type = MYSQL_TYPE_LONGLONG;
        binds[0].buffer = &id;

        binds[1].buffer_type = MYSQL_TYPE_STRING;
        binds[1].buffer = name;
        binds[1].buffer_length = sizeof(name);
        binds[1].length = &name_len;

        binds[2].buffer_type = MYSQL_TYPE_STRING;
        binds[2].buffer = email;
        binds[2].buffer_length = sizeof(email);
        binds[2].length = &email_len;

        binds[3].buffer_type = MYSQL_TYPE_STRING;
        binds[3].buffer = created;
        binds[3].buffer_length = sizeof(created);
        binds[3].length = &created_len;
    }

    User to_user() const {
        return User{id, std::string(name, name_len), std::string(email, email_len),
                    std::string(created, created_len)};
    }
};

constexpr const char* kSelectColumns =
    "id, name, email, DATE_FORMAT(created_at, '%Y-%m-%d %H:%i:%s')";

}  // namespace

Database::Database(const DbConfig& cfg) {
    if (!is_safe_identifier(cfg.database)) {
        throw std::runtime_error("非法的数据库名: " + cfg.database);
    }

    conn_ = mysql_init(nullptr);
    if (conn_ == nullptr) throw std::runtime_error("mysql_init 失败");

    if (mysql_real_connect(conn_, cfg.host.c_str(), cfg.user.c_str(), cfg.password.c_str(), nullptr,
                           static_cast<unsigned int>(cfg.port), nullptr, CLIENT_FOUND_ROWS) == nullptr) {
        const std::string detail = mysql_error(conn_);
        mysql_close(conn_);
        conn_ = nullptr;
        throw std::runtime_error("连接 MySQL 失败 (" + cfg.host + ":" +
                                 std::to_string(cfg.port) + "): " + detail);
    }

    mysql_set_character_set(conn_, "utf8mb4");

    const std::string create_database = "CREATE DATABASE IF NOT EXISTS `" + cfg.database +
                                        "` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci";
    if (mysql_query(conn_, create_database.c_str()) != 0) {
        throw_sql("创建数据库失败", mysql_error(conn_));
    }
    if (mysql_select_db(conn_, cfg.database.c_str()) != 0) {
        throw_sql("切换数据库失败", mysql_error(conn_));
    }
}

Database::~Database() {
    if (conn_ != nullptr) mysql_close(conn_);
}

void Database::ensure_schema() {
    constexpr const char* kCreateTable =
        "CREATE TABLE IF NOT EXISTS users ("
        "  id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,"
        "  name VARCHAR(64) NOT NULL,"
        "  email VARCHAR(128) NOT NULL,"
        "  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,"
        "  PRIMARY KEY (id),"
        "  UNIQUE KEY uk_users_email (email)"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci";
    if (mysql_query(conn_, kCreateTable) != 0) throw_sql("建表失败", mysql_error(conn_));
}

std::vector<User> Database::list_users() {
    Statement stmt(conn_, std::string("SELECT ") + kSelectColumns + " FROM users ORDER BY id");
    stmt.execute();

    RowBuffers buffers;
    if (mysql_stmt_bind_result(stmt.get(), buffers.binds) != 0) {
        throw_sql("绑定结果失败", mysql_stmt_error(stmt.get()));
    }
    if (mysql_stmt_store_result(stmt.get()) != 0) {
        throw_sql("取回结果失败", mysql_stmt_error(stmt.get()));
    }

    std::vector<User> users;
    while (true) {
        const int rc = mysql_stmt_fetch(stmt.get());
        if (rc == MYSQL_NO_DATA) break;
        if (rc != 0) throw_sql("读取结果失败", mysql_stmt_error(stmt.get()));
        users.push_back(buffers.to_user());
    }
    return users;
}

std::optional<User> Database::get_user(long long id) {
    Statement stmt(conn_, std::string("SELECT ") + kSelectColumns + " FROM users WHERE id = ?");

    long long id_value = id;
    MYSQL_BIND param[1];
    bind_id(param[0], id_value);
    stmt.bind_params(param);
    stmt.execute();

    RowBuffers buffers;
    if (mysql_stmt_bind_result(stmt.get(), buffers.binds) != 0) {
        throw_sql("绑定结果失败", mysql_stmt_error(stmt.get()));
    }

    const int rc = mysql_stmt_fetch(stmt.get());
    if (rc == MYSQL_NO_DATA) return std::nullopt;
    if (rc != 0) throw_sql("读取结果失败", mysql_stmt_error(stmt.get()));
    return buffers.to_user();
}

long long Database::create_user(const std::string& name, const std::string& email) {
    Statement stmt(conn_, "INSERT INTO users (name, email) VALUES (?, ?)");

    MYSQL_BIND param[2];
    unsigned long name_len = 0;
    unsigned long email_len = 0;
    bind_text(param[0], name, name_len);
    bind_text(param[1], email, email_len);
    stmt.bind_params(param);
    stmt.execute();

    return static_cast<long long>(mysql_stmt_insert_id(stmt.get()));
}

bool Database::update_user(long long id, const std::string& name, const std::string& email) {
    Statement stmt(conn_, "UPDATE users SET name = ?, email = ? WHERE id = ?");

    MYSQL_BIND param[3];
    unsigned long name_len = 0;
    unsigned long email_len = 0;
    long long id_value = id;
    bind_text(param[0], name, name_len);
    bind_text(param[1], email, email_len);
    bind_id(param[2], id_value);
    stmt.bind_params(param);
    stmt.execute();

    return mysql_stmt_affected_rows(stmt.get()) > 0;
}

bool Database::delete_user(long long id) {
    Statement stmt(conn_, "DELETE FROM users WHERE id = ?");

    MYSQL_BIND param[1];
    long long id_value = id;
    bind_id(param[0], id_value);
    stmt.bind_params(param);
    stmt.execute();

    return mysql_stmt_affected_rows(stmt.get()) > 0;
}

}  // namespace app