#include "common.hpp"
#include <regex>

std::string check(const std::string& source) {
    if (source.empty()) {
        return "Empty file";
    }
    if (source.find('\0') != std::string::npos) {
        return "Expected a text source file";
    }
    static const std::regex mainFunction(R"(\bint\s+main\s*\()");
    if (!std::regex_search(source, mainFunction)) {
        return "Missing int main()";
    }
    return "";
}

void analyze(const Request& request, Response& response) {
    auto report = Json::parse(request.body, nullptr, false);
    std::string id = report.is_object() ? report.value("id", "") : "";
    std::string assignment = report.is_object() ? report.value("assignment", "") : "";
    if (!std::regex_match(id, std::regex("[0-9]{1,30}"))
        || !std::regex_match(assignment, std::regex("[A-Za-z0-9_-]{1,64}"))) {
        reply(response, 400, {{"error", "Invalid submission"}});
        return;
    }

    httplib::Client store(setting("STORE_URL", "http://localhost:8081"));
    timeout(store, 5);
    auto file = store.Get("/artifacts/" + id);
    if (!file || file->status != 200) {
        reply(response, 503, {{"error", "Cannot read artifact from Store"}});
        return;
    }
    auto problem = check(file->body);
    report["success"] = problem.empty();
    report["status"] = problem.empty() ? "PASSED" : "FAILED";
    report["details"] = problem.empty() ? "Found int main()" : problem;
    fs::create_directories(assignment);
    save(fs::path(assignment) / (id + ".json"), report.dump());
    reply(response, 201, report);
}

void summary(const Request& request, Response& response) {
    std::string assignment = request.matches[1];
    Json reports = Json::array();
    int passed = 0;
    if (fs::is_directory(assignment)) {
        for (const auto& entry : fs::directory_iterator(assignment)) {
            if (entry.path().extension() == ".json") {
                std::ifstream file(entry.path());
                Json report = Json::parse(file);
                if (report.at("success") == true) {
                    ++passed;
                }
                reports.push_back(report);
            }
        }
    }
    reply(response, 200, {{"assignment", assignment}, {"total", reports.size()},
                          {"passed", passed}, {"failed", reports.size() - passed}, {"reports", reports}});
}

int main() {
    httplib::Server server;
    server.Post("/reports", analyze);
    server.Get(R"(/assignments/([A-Za-z0-9_-]{1,64})/reports)", summary);
    return run(server);
}
