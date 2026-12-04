#include "app/greet.hpp"

namespace app {

std::string greet(const std::string& name) {
    return "Hello, " + (name.empty() ? std::string{"world"} : name) + "!";
}

long long sum(long long a, long long b) { return a + b; }

}  // namespace app