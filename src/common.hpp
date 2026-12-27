#pragma once

#include <httplib.h>
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

using Json = nlohmann::json;
using httplib::Request;
using httplib::Response;
namespace fs = std::filesystem;

inline std::string setting(const char* key, const std::string& fallback) {
    const char* value = std::getenv(key);
    return value ? value : fallback;
}

inline void reply(Response& response, int status, const Json& data) {
    response.status = status;
    response.set_content(data.dump(), "application/json; charset=utf-8");
}

inline void save(const fs::path& path, const std::string& data) {
    std::string temp = path.string() + ".tmp";
    std::ofstream file(temp, std::ios::binary);
    file.write(data.data(), data.size());
    file.close();
    if (!file) {
        throw std::runtime_error("Cannot save file");
    }
    fs::rename(temp, path);
}

inline void timeout(httplib::Client& client, int seconds) {
    client.set_connection_timeout(2);
    client.set_write_timeout(5);
    client.set_read_timeout(seconds);
}

inline int run(httplib::Server& server) {
    server.set_payload_max_length(10 * 1024 * 1024);
    server.set_exception_handler([](const Request&, Response& response, std::exception_ptr error) {
        try {
            std::rethrow_exception(error);
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
        }
        reply(response, 500, {{"error", "Internal service error"}});
    });
    server.set_error_handler([](const Request&, Response& response) {
        if (response.body.empty()) {
            reply(response, response.status, {{"error", httplib::status_message(response.status)}});
        }
    });
    int port = std::stoi(setting("PORT", "8080"));
    return server.listen("0.0.0.0", port) ? 0 : 1;
}
