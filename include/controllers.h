#ifndef SMART_TRAVEL_CONTROLLERS_H
#define SMART_TRAVEL_CONTROLLERS_H

#include <crow.h>
#include "auth_service.h"
#include "catalog_service.h"
#include "planning_service.h"
#include "security.h"

#include <optional>
#include <string>

namespace ApiHelpers {

inline crow::response jsonError(int code, const std::string& message) {
    crow::json::wvalue body;
    body["success"] = false;
    body["error"] = message;
    crow::response res(code, body);
    res.set_header("Content-Type", "application/json");
    return res;
}

inline crow::response jsonOk(crow::json::wvalue&& body, int code = 200) {
    body["success"] = true;
    crow::response res(code, body);
    res.set_header("Content-Type", "application/json");
    return res;
}

inline std::optional<SessionUser> authenticate(const crow::request& req,
                                               const SessionManager& sessions,
                                               crow::response& out_err) {
    std::string token = Security::extractSessionToken(req);
    auto user = sessions.getSession(token);
    if (!user.has_value()) {
        out_err = jsonError(401, "Authentication required. Please log in.");
        return std::nullopt;
    }
    return user;
}

inline std::optional<SessionUser> authenticateAdmin(const crow::request& req,
                                                    const SessionManager& sessions,
                                                    crow::response& out_err) {
    auto user = authenticate(req, sessions, out_err);
    if (!user.has_value()) return std::nullopt;
    if (user->role != "admin") {
        out_err = jsonError(403, "Admin privileges required.");
        return std::nullopt;
    }
    return user;
}

inline crow::json::wvalue destinationToJson(const Destination& d) {
    crow::json::wvalue j;
    j["destination_id"]   = d.destination_id;
    j["category_id"]      = d.category_id;
    j["category_name"]    = d.category_name;
    j["name"]             = d.name;
    j["country"]          = d.country;
    j["description"]      = d.description;
    j["image_path"]       = d.image_path;
    j["rating"]           = d.rating;
    j["estimated_budget"] = d.estimated_budget;
    j["popularity"]       = d.popularity;
    j["available_slots"]  = d.available_slots;
    j["best_season"]      = d.best_season;
    j["recommended_days"] = d.recommended_days;
    return j;
}

inline crow::json::wvalue tripToJson(const TripRecord& t) {
    crow::json::wvalue j;
    j["trip_id"]            = t.trip_id;
    j["user_id"]            = t.user_id;
    j["destination_id"]     = t.destination_id;
    j["destination_name"]   = t.destination_name;
    j["country"]            = t.country;
    j["trip_title"]         = t.trip_title;
    j["departure_date"]     = t.departure_date;
    j["return_date"]        = t.return_date;
    j["num_travelers"]      = t.num_travelers;
    j["preferences"]        = t.preferences;
    j["estimated_budget"]   = t.estimated_budget;
    j["transport_cost"]     = t.transport_cost;
    j["accommodation_cost"] = t.accommodation_cost;
    j["food_cost"]          = t.food_cost;
    j["activities_cost"]    = t.activities_cost;
    j["other_cost"]         = t.other_cost;
    j["trip_status"]        = t.trip_status;
    return j;
}

} // namespace ApiHelpers

void registerAuthRoutes(crow::SimpleApp& app,
                        AuthService& auth_service,
                        PlanningService& planning_service,
                        SessionManager& sessions);

void registerDestinationRoutes(crow::SimpleApp& app,
                               CatalogService& catalog_service,
                               PlanningService& planning_service,
                               SessionManager& sessions);

void registerTripBookingRoutes(crow::SimpleApp& app,
                               CatalogService& catalog_service,
                               PlanningService& planning_service,
                               SessionManager& sessions);

void registerAdminRoutes(crow::SimpleApp& app,
                         CatalogService& catalog_service,
                         PlanningService& planning_service,
                         SessionManager& sessions);

void registerPageAndStaticRoutes(crow::SimpleApp& app);

#endif // SMART_TRAVEL_CONTROLLERS_H
