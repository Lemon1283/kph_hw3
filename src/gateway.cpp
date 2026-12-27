#include "common.hpp"
#include <ctime>
#include <regex>

void submit(const Request& request, Response& response) {
    auto student = request.get_file_value("student").content;
    auto assignment = request.get_file_value("assignment").content;
    auto file = request.get_file_value("file");
    if (student.find_first_not_of(" \t\r\n") == std::string::npos || student.size() > 200
        || !std::regex_match(assignment, std::regex("[A-Za-z0-9_-]{1,64}"))
        || file.filename.empty()) {
        reply(response, 400, {{"error", "Expected student, assignment (letters, digits, _ or -) and file"}});
        return;
    }

    Json submission = {{"student", student}, {"assignment", assignment},
                       {"filename", file.filename}, {"submitted_at", std::time(nullptr)}};
    try {
        submission.dump();
    } catch (const Json::type_error&) {
        reply(response, 400, {{"error", "Invalid metadata"}});
        return;
    }

    httplib::Client store(setting("STORE_URL", "http://localhost:8081"));
    timeout(store, 5);
    auto saved = store.Post("/artifacts", file.content, "application/octet-stream");
    if (!saved || saved->status != 201) {
        reply(response, 503, {{"error", "Store unavailable or failed to save artifact"}});
        return;
    }
    std::string id = Json::parse(saved->body).at("id");
    submission["id"] = id;
    save(id + ".json", submission.dump());

    httplib::Client analyze(setting("ANALYZE_URL", "http://localhost:8082"));
    timeout(analyze, 12);
    auto report = analyze.Post("/reports", submission.dump(), "application/json");
    if (!report || report->status != 201) {
        std::string message = "Analyze unavailable or failed to create report";
        if (report && report->status == 503) {
            message = "Analyze could not retrieve artifact from Store";
        }
        reply(response, 503, {{"error", message}, {"id", id}, {"saved", true}});
        return;
    }
    reply(response, 201, Json::parse(report->body));
}

int main() {
    httplib::Server server;
    server.Post("/submissions", submit);
    server.Get(R"(/assignments/[A-Za-z0-9_-]{1,64}/reports)", [](const Request& request, Response& response) {
        httplib::Client analyze(setting("ANALYZE_URL", "http://localhost:8082"));
        timeout(analyze, 12);
        auto result = analyze.Get(request.path);
        if (!result || result->status != 200) {
            reply(response, 503, {{"error", "Analyze unavailable or failed to read reports"}});
            return;
        }
        reply(response, 200, Json::parse(result->body));
    });
    return run(server);
}
