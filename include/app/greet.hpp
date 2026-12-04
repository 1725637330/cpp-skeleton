#pragma once

#include <string>

namespace app {

/// 生成问候语；名字为空时回退到 "world"。
std::string greet(const std::string& name);

/// 两数相加（演示纯逻辑，方便单元测试）。
long long sum(long long a, long long b);

}  // namespace app