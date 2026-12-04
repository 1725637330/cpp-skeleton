#include "app/validation.hpp"

#include <string>

namespace app {
namespace {

bool looks_like_email(const std::string& email) {
    const auto at = email.find('@');
    if (at == std::string::npos || at == 0 || at + 1 >= email.size()) return false;
    // 只允许一个 @
    if (email.find('@', at + 1) != std::string::npos) return false;
    // 域名部分至少要有一个点，且点后面还有字符
    const auto dot = email.find('.', at);
    if (dot == std::string::npos) return false;
    return dot + 1 < email.size();
}

}  // namespace

std::string trim(const std::string& text) {
    constexpr const char* kWhitespace = " \t\r\n";
    const auto begin = text.find_first_not_of(kWhitespace);
    if (begin == std::string::npos) return {};
    const auto end = text.find_last_not_of(kWhitespace);
    return text.substr(begin, end - begin + 1);
}

std::optional<std::string> validate_user(const UserInput& input) {
    if (input.name.empty()) return "name 不能为空";
    if (input.name.size() > 64) return "name 不能超过 64 个字符";
    if (input.email.empty()) return "email 不能为空";
    if (input.email.size() > 128) return "email 不能超过 128 个字符";
    if (!looks_like_email(input.email)) return "email 格式不正确";
    return std::nullopt;
}

}  // namespace app