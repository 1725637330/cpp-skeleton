#include "app/server.hpp"

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <exception>
#include <stdexcept>
#include <string>

#include "app/greet.hpp"

namespace app {
namespace {

using json = nlohmann::json;

void send_json(httplib::Response& res, const json& body, int status = 200) {
    res.status = status;
    res.set_content(body.dump(), "application/json; charset=utf-8");
}

}  // namespace

void run_server(int port, const std::string& host) {
    httplib::Server svr;

    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        send_json(res, json{{"status", "ok"}});
    });

    svr.Get("/api/hello", [](const httplib::Request& req, httplib::Response& res) {
        const std::string name = req.has_param("name") ? req.get_param_value("name") : "";
        send_json(res, json{{"message", greet(name)}});
    });

    svr.Get("/api/sum", [](const httplib::Request& req, httplib::Response& res) {
        if (!req.has_param("a") || !req.has_param("b")) {
            send_json(res, json{{"error", "query params 'a' and 'b' are required"}}, 400);
            return;
        }
        try {
            const auto a = std::stoll(req.get_param_value("a"));
            const auto b = std::stoll(req.get_param_value("b"));
            send_json(res, json{{"sum", sum(a, b)}});
        } catch (const std::exception&) {
            send_json(res, json{{"error", "a and b must be integers"}}, 400);
        }
    });

    svr.Post("/api/echo", [](const httplib::Request& req, httplib::Response& res) {
        send_json(res, json{{"echo", req.body}});
    });

    // 注意：cpp-httplib 的 error handler 对所有 >=400 的响应都会触发，
    // 包括业务代码里自己设的 4xx。body 非空时说明已经写好了内容，别覆盖。
    svr.set_error_handler([](const httplib::Request&, httplib::Response& res) {
        if (res.body.empty()) {
            send_json(res, json{{"error", "not found"}}, res.status);
        }
    });

    spdlog::info("cpp_skeleton listening on http://{}:{}", host, port);
    if (!svr.listen(host, port)) {
        throw std::runtime_error("failed to bind " + host + ":" + std::to_string(port));
    }
}

}  // namespace app