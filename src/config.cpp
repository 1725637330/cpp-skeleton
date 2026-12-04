#include "app/config.hpp"

#include <cstdlib>
#include <string>
#include <utility>

namespace app {
namespace {

std::string env_or(const char* key, std::string fallback) {
    const char* value = std::getenv(key);
    return (value != nullptr && *value != '\0') ? std::string{value} : std::move(fallback);
}

}  // namespace

DbConfig DbConfig::from_env() {
    DbConfig cfg;
    cfg.host = env_or("DB_HOST", cfg.host);
    if (const char* port = std::getenv("DB_PORT"); port != nullptr && *port != '\0') {
        cfg.port = std::atoi(port);
    }
    cfg.user = env_or("DB_USER", cfg.user);
    cfg.password = env_or("DB_PASSWORD", cfg.password);
    cfg.database = env_or("DB_NAME", cfg.database);
    return cfg;
}

}  // namespace app