#include "controllers.h"

#include <fstream>
#include <sstream>
#include <unordered_map>

namespace {

std::string readTextOrBinaryFile(const std::string& path, bool& out_ok) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        out_ok = false;
        return "";
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    out_ok = true;
    return ss.str();
}

std::string mimeTypeForPath(const std::string& path) {
    auto endsWith = [&](const std::string& ext) {
        if (path.size() < ext.size()) return false;
        return path.compare(path.size() - ext.size(), ext.size(), ext) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    if (endsWith(".png"))  return "image/png";
    if (endsWith(".jpg") || endsWith(".jpeg")) return "image/jpeg";
    if (endsWith(".webp")) return "image/webp";
    if (endsWith(".svg"))  return "image/svg+xml";
    return "application/octet-stream";
}

crow::response serveTemplate(const std::string& filename) {
    bool ok = false;
    std::string html = readTextOrBinaryFile("templates/" + filename, ok);
    if (!ok) {
        crow::response res(404, "Page not found: " + filename);
        res.set_header("Content-Type", "text/plain; charset=utf-8");
        return res;
    }
    crow::response res(200, html);
    res.set_header("Content-Type", "text/html; charset=utf-8");
    return res;
}

} // namespace

void registerPageAndStaticRoutes(crow::SimpleApp& app) {
    // 14 Required HTML5 Pages
    CROW_ROUTE(app, "/")([]()                     { return serveTemplate("welcome.html"); });
    CROW_ROUTE(app, "/welcome")([]()              { return serveTemplate("welcome.html"); });
    CROW_ROUTE(app, "/login")([]()                { return serveTemplate("login.html"); });
    CROW_ROUTE(app, "/register")([]()             { return serveTemplate("register.html"); });
    CROW_ROUTE(app, "/dashboard")([]()            { return serveTemplate("dashboard.html"); });
    CROW_ROUTE(app, "/explore")([]()              { return serveTemplate("explore.html"); });
    CROW_ROUTE(app, "/destination")([]()          { return serveTemplate("destination_details.html"); });
    CROW_ROUTE(app, "/plan-trip")([]()            { return serveTemplate("plan_trip.html"); });
    CROW_ROUTE(app, "/booking-confirmation")([]() { return serveTemplate("booking_confirmation.html"); });
    CROW_ROUTE(app, "/my-trips")([]()             { return serveTemplate("my_trips.html"); });
    CROW_ROUTE(app, "/favorites")([]()            { return serveTemplate("favorites.html"); });
    CROW_ROUTE(app, "/profile")([]()              { return serveTemplate("profile.html"); });
    CROW_ROUTE(app, "/budget-calculator")([]()    { return serveTemplate("budget_calculator.html"); });
    CROW_ROUTE(app, "/trip-history")([]()         { return serveTemplate("trip_history.html"); });
    CROW_ROUTE(app, "/admin")([]()                { return serveTemplate("admin.html"); });

    // Static assets (CSS, JS, destination images) with path-traversal protection
    CROW_ROUTE(app, "/static/<path>")([](const std::string& rel_path) {
        if (rel_path.find("..") != std::string::npos || rel_path.find('\\') != std::string::npos) {
            return crow::response(403, "Forbidden path.");
        }
        bool ok = false;
        std::string full_path = "static/" + rel_path;
        std::string content = readTextOrBinaryFile(full_path, ok);
        if (!ok) {
            return crow::response(404, "Asset not found.");
        }
        crow::response res(200, content);
        res.set_header("Content-Type", mimeTypeForPath(full_path));
        res.set_header("Cache-Control", "public, max-age=3600");
        return res;
    });
}
