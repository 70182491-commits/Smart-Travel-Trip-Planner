#include "controllers.h"

void registerAuthRoutes(crow::SimpleApp& app,
                        AuthService& auth_service,
                        PlanningService& planning_service,
                        SessionManager& sessions) {
    // POST /api/auth/register
    CROW_ROUTE(app, "/api/auth/register").methods(crow::HTTPMethod::Post)(
        [&auth_service, &planning_service](const crow::request& req) {
            auto body = crow::json::load(req.body);
            if (!body) {
                return ApiHelpers::jsonError(400, "Invalid JSON payload.");
            }

            std::string full_name = body.has("full_name") ? std::string(body["full_name"].s()) : "";
            std::string email     = body.has("email")     ? std::string(body["email"].s())     : "";
            std::string password  = body.has("password")  ? std::string(body["password"].s())  : "";
            std::string phone     = body.has("phone")     ? std::string(body["phone"].s())     : "";
            std::string city      = body.has("city")      ? std::string(body["city"].s())      : "";
            std::string country   = body.has("country")   ? std::string(body["country"].s())   : "";

            AuthResult result = auth_service.registerCustomer(full_name, email, password, phone, city, country);
            if (!result.success) {
                return ApiHelpers::jsonError(result.status_code, result.error);
            }

            planning_service.recordAction(result.user.user_id, "REGISTER", result.user.email, "Created customer account");

            crow::json::wvalue payload;
            payload["token"] = result.token;
            payload["user"]["user_id"]   = result.user.user_id;
            payload["user"]["full_name"] = result.user.full_name;
            payload["user"]["email"]     = result.user.email;
            payload["user"]["role"]      = result.user.role;

            crow::response res = ApiHelpers::jsonOk(std::move(payload), 201);
            res.set_header("Set-Cookie", "stp_session=" + result.token + "; Path=/; HttpOnly; SameSite=Lax");
            return res;
        }
    );

    // POST /api/auth/login
    CROW_ROUTE(app, "/api/auth/login").methods(crow::HTTPMethod::Post)(
        [&auth_service, &planning_service](const crow::request& req) {
            auto body = crow::json::load(req.body);
            if (!body) {
                return ApiHelpers::jsonError(400, "Invalid JSON payload.");
            }

            std::string email    = body.has("email")    ? std::string(body["email"].s())    : "";
            std::string password = body.has("password") ? std::string(body["password"].s()) : "";

            AuthResult result = auth_service.login(email, password);
            if (!result.success) {
                return ApiHelpers::jsonError(result.status_code, result.error);
            }

            planning_service.recordAction(result.user.user_id, "LOGIN", result.user.email, "Signed in as " + result.user.role);

            crow::json::wvalue payload;
            payload["token"] = result.token;
            payload["user"]["user_id"]   = result.user.user_id;
            payload["user"]["full_name"] = result.user.full_name;
            payload["user"]["email"]     = result.user.email;
            payload["user"]["role"]      = result.user.role;

            crow::response res = ApiHelpers::jsonOk(std::move(payload), 200);
            res.set_header("Set-Cookie", "stp_session=" + result.token + "; Path=/; HttpOnly; SameSite=Lax");
            return res;
        }
    );

    // POST /api/auth/logout
    CROW_ROUTE(app, "/api/auth/logout").methods(crow::HTTPMethod::Post)(
        [&auth_service](const crow::request& req) {
            std::string token = Security::extractSessionToken(req);
            auth_service.logout(token);
            crow::json::wvalue payload;
            payload["message"] = "Logged out successfully.";
            crow::response res = ApiHelpers::jsonOk(std::move(payload), 200);
            res.set_header("Set-Cookie", "stp_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax");
            return res;
        }
    );

    // GET /api/auth/me
    CROW_ROUTE(app, "/api/auth/me").methods(crow::HTTPMethod::Get)(
        [&auth_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            QueryResult q = auth_service.getProfile(user->user_id);
            if (!q.success || q.rows.empty()) {
                return ApiHelpers::jsonError(404, "User profile not found.");
            }

            const DbRow& r = q.rows[0];
            crow::json::wvalue payload;
            payload["user"]["user_id"]            = r.getInt("user_id");
            payload["user"]["full_name"]          = r.getString("full_name");
            payload["user"]["email"]              = r.getString("email");
            payload["user"]["role"]               = r.getString("role");
            payload["user"]["phone"]              = r.getString("phone");
            payload["user"]["city"]               = r.getString("city");
            payload["user"]["country"]            = r.getString("country");
            payload["user"]["preferred_currency"] = r.getString("preferred_currency", "USD");
            payload["user"]["bio"]                = r.getString("bio");
            payload["user"]["created_at"]         = r.getString("created_at");
            if (!r.isNull("admin_title")) {
                payload["user"]["admin_title"]  = r.getString("admin_title");
                payload["user"]["department"]   = r.getString("department");
                payload["user"]["access_level"] = r.getString("access_level");
            }
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // PUT /api/profile
    CROW_ROUTE(app, "/api/profile").methods(crow::HTTPMethod::Put)(
        [&auth_service, &planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            std::string full_name = body.has("full_name") ? std::string(body["full_name"].s()) : user->full_name;
            std::string phone     = body.has("phone")     ? std::string(body["phone"].s())     : "";
            std::string city      = body.has("city")      ? std::string(body["city"].s())      : "";
            std::string country   = body.has("country")   ? std::string(body["country"].s())   : "";
            std::string currency  = body.has("preferred_currency") ? std::string(body["preferred_currency"].s()) : "USD";
            std::string bio       = body.has("bio")       ? std::string(body["bio"].s())       : "";

            ExecResult upd = auth_service.updateProfile(user->user_id, full_name, phone, city, country, currency, bio);
            if (!upd.success) {
                return ApiHelpers::jsonError(400, upd.error);
            }

            planning_service.recordAction(user->user_id, "UPDATE_PROFILE", full_name, "Updated profile details");
            crow::json::wvalue payload;
            payload["message"] = "Profile updated successfully.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );
}
