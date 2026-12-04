#include <spdlog/spdlog.h>

#include <cstdlib>
#include <exception>
#include <string>

#include "app/config.hpp"
#include "app/db.hpp"
#include "app/server.hpp"

namespace {

std::string env_or(const char* key, const std::string& fallback) {
    const char* v = std::getenv(key);
    return (v != nullptr && *v != '\0') ? std::string{v} : fallback;
}

}  // namespace

int main() {
    const std::string host = env_or("HOST", "0.0.0.0");
    const int port = std::atoi(env_or("PORT", "8080").c_str());

    if (const char* level = std::getenv("LOG_LEVEL"); level != nullptr) {
        spdlog::set_level(spdlog::level::from_str(level));
    }

    spdlog::info("cpp_skeleton v0.2.0 starting");
    try {
        const auto cfg = app::DbConfig::from_env();
        app::Database db(cfg);
        db.ensure_schema();
        spdlog::info("已连接 MySQL {}:{}/{}", cfg.host, cfg.port, cfg.database);
        app::run_server(port, host, db);
    } catch (const std::exception& e) {
        spdlog::error("启动失败: {}", e.what());
        return 1;
    }
    return 0;
}