#include "common.hpp"
#include <chrono>
#include <mutex>

std::string store(const std::string& data) {
    static std::mutex mutex;
    std::lock_guard<std::mutex> lock(mutex);
    auto id = std::chrono::system_clock::now().time_since_epoch().count();
    while (fs::exists(std::to_string(id))) {
        ++id;
    }
    save(std::to_string(id), data);
    return std::to_string(id);
}

int main() {
    httplib::Server server;
    server.Post("/artifacts", [](const Request& request, Response& response) {
        reply(response, 201, {{"id", store(request.body)}});
    });
    server.Get(R"(/artifacts/([0-9]+))", [](const Request& request, Response& response) {
        std::string id = request.matches[1];
        if (!fs::exists(id)) {
            reply(response, 404, {{"error", "Artifact not found"}});
            return;
        }
        std::ifstream file(id, std::ios::binary);
        if (!file) {
            throw std::runtime_error("Cannot open artifact");
        }
        std::ostringstream data;
        data << file.rdbuf();
        response.set_content(data.str(), "application/octet-stream");
    });
    return run(server);
}
