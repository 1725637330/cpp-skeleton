#pragma once

#include <optional>
#include <string>

namespace app {

struct UserInput {
    std::string name;
    std::string email;
};

/// 校验创建/更新用户的输入。合法返回 nullopt，否则返回错误说明。
std::optional<std::string> validate_user(const UserInput& input);

/// 去掉首尾空白（空格、制表、换行）。
std::string trim(const std::string& text);

}  // namespace app