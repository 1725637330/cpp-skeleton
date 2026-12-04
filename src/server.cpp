#include "app/server.hpp"

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>

#include <exception>
#include <optional>
#include <stdexcept>
#include <string>

#include "app/db.hpp"
#include "app/greet.hpp"
#include "app/validation.hpp"

namespace app {
namespace {

using json = nlohmann::json;

void send_json(httplib::Response& res, const json& body, int status = 200) {
    res.status = status;
    res.set_content(body.dump(), "application/json; charset=utf-8");
}

json user_to_json(const User& user) {
    return json{{"id", user.id},
                {"name", user.name},
                {"email", user.email},
                {"created_at", user.created_at}};
}

/// 解析请求体里的 name / email，去掉首尾空白后校验。
std::optional<UserInput> parse_user_body(const httplib::Request& req, std::string& error) {
    json body;
    try {
        body = json::parse(req.body);
    } catch (const json::exception&) {
        error = "请求体不是合法 JSON";
        return std::nullopt;
    }
    if (!body.is_object()) {
        error = "请求体必须是 JSON 对象";
        return std::nullopt;
    }

    UserInput input;
    if (body.contains("name") && body.at("name").is_string()) {
        input.name = trim(body.at("name").get<std::string>());
    }
    if (body.contains("email") && body.at("email").is_string()) {
        input.email = trim(body.at("email").get<std::string>());
    }

    if (const auto invalid = validate_user(input)) {
        error = *invalid;
        return std::nullopt;
    }
    return input;
}

/// 路径里的 id，非法返回 nullopt。
std::optional<long long> parse_id(const httplib::Request& req) {
    try {
        return std::stoll(req.matches[1].str());
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

}  // namespace

void run_server(int port, const std::string& host, Database& db) {
    httplib::Server svr;

    // ---- 基础接口 ----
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

    // ---- users CRUD ----
    svr.Get("/api/users", [&db](const httplib::Request&, httplib::Response& res) {
        try {
            json list = json::array();
            for (const auto& user : db.list_users()) list.push_back(user_to_json(user));
            send_json(res, list);
        } catch (const std::exception& e) {
            spdlog::error("list_users 失败: {}", e.what());
            send_json(res, json{{"error", "数据库错误"}}, 500);
        }
    });

    svr.Get(R"(/api/users/(\d+))", [&db](const httplib::Request& req, httplib::Response& res) {
        const auto id = parse_id(req);
        if (!id) {
            send_json(res, json{{"error", "id 不合法"}}, 400);
            return;
        }
        try {
            const auto user = db.get_user(*id);
            if (!user) {
                send_json(res, json{{"error", "用户不存在"}}, 404);
                return;
            }
            send_json(res, user_to_json(*user));
        } catch (const std::exception& e) {
            spdlog::error("get_user 失败: {}", e.what());
            send_json(res, json{{"error", "数据库错误"}}, 500);
        }
    });

    svr.Post("/api/users", [&db](const httplib::Request& req, httplib::Response& res) {
        std::string error;
        const auto input = parse_user_body(req, error);
        if (!input) {
            send_json(res, json{{"error", error}}, 400);
            return;
        }
        try {
            const auto id = db.create_user(input->name, input->email);
            if (const auto created = db.get_user(id)) {
                send_json(res, user_to_json(*created), 201);
            } else {
                send_json(res, json{{"id", id}, {"name", input->name}, {"email", input->email}},
                          201);
            }
        } catch (const DuplicateEmail&) {
            send_json(res, json{{"error", "email 已存在"}}, 409);
        } catch (const std::exception& e) {
            spdlog::error("create_user 失败: {}", e.what());
            send_json(res, json{{"error", "数据库错误"}}, 500);
        }
    });

    svr.Put(R"(/api/users/(\d+))", [&db](const httplib::Request& req, httplib::Response& res) {
        const auto id = parse_id(req);
        if (!id) {
            send_json(res, json{{"error", "id 不合法"}}, 400);
            return;
        }
        std::string error;
        const auto input = parse_user_body(req, error);
        if (!input) {
            send_json(res, json{{"error", error}}, 400);
            return;
        }
        try {
            if (!db.update_user(*id, input->name, input->email)) {
                send_json(res, json{{"error", "用户不存在"}}, 404);
                return;
            }
            const auto updated = db.get_user(*id);
            if (!updated) {
                send_json(res, json{{"error", "用户不存在"}}, 404);
                return;
            }
            send_json(res, user_to_json(*updated));
        } catch (const DuplicateEmail&) {
            send_json(res, json{{"error", "email 已存在"}}, 409);
        } catch (const std::exception& e) {
            spdlog::error("update_user 失败: {}", e.what());
            send_json(res, json{{"error", "数据库错误"}}, 500);
        }
    });

    svr.Delete(R"(/api/users/(\d+))", [&db](const httplib::Request& req, httplib::Response& res) {
        const auto id = parse_id(req);
        if (!id) {
            send_json(res, json{{"error", "id 不合法"}}, 400);
            return;
        }
        try {
            if (!db.delete_user(*id)) {
                send_json(res, json{{"error", "用户不存在"}}, 404);
                return;
            }
            send_json(res, json{{"deleted", *id}});
        } catch (const std::exception& e) {
            spdlog::error("delete_user 失败: {}", e.what());
            send_json(res, json{{"error", "数据库错误"}}, 500);
        }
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