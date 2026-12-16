#include <crow.h>
#include "auth_service.h"
#include "catalog_service.h"
#include "config.h"
#include "controllers.h"
#include "database.h"
#include "planning_service.h"
#include "security.h"

#include <iostream>
#include <string>

int main() {
    const std::string config_path = "config/db_config.json";
    AppConfig config = loadAppConfig(config_path);

    Database db(config);
    if (db.connect()) {
        std::cout << "[MySQL] Connected to database '" << config.db_name
                  << "' on " << config.db_host << ":" << config.db_port << "\n";
    } else {
        std::cerr << "[MySQL] Connection failed: " << db.lastError() << "\n"
                  << "        Check config/db_config.json and restart.\n";
    }

    SessionManager sessions;
    AuthService auth_service(db, sessions);
    CatalogService catalog_service(db);
    PlanningService planning_service(db, catalog_service);

    std::string sync_err;
    if (catalog_service.reloadFromDb(sync_err)) {
        std::cout << "[DS] Synchronized MySQL destinations & travel_routes into Hash Table and Graph.\n";
    } else {
        std::cerr << "[DS] Initial catalog sync skipped/failed: " << sync_err << "\n";
    }

    crow::SimpleApp app;

    // Health check route
    CROW_ROUTE(app, "/api/health")([&db, &config]() {
        crow::json::wvalue res;
        res["status"] = "ok";
        res["backend"] = "C++17 / Crow";
        res["database"] = config.db_name;

        bool connected = db.isConnected();
        res["database_connected"] = connected;

        if (connected) {
            QueryResult q = db.executeSelect(
                "SELECT COUNT(*) AS total_destinations FROM destinations WHERE is_active = ?",
                { DbParam::fromInt(1) }
            );
            if (q.success && !q.rows.empty()) {
                res["active_destinations"] = q.rows[0].getInt("total_destinations");
            } else {
                res["db_query_error"] = q.error;
            }
        } else {
            res["db_error"] = db.lastError();
        }
        return res;
    });

    registerPageAndStaticRoutes(app);
    registerAuthRoutes(app, auth_service, planning_service, sessions);
    registerDestinationRoutes(app, catalog_service, planning_service, sessions);
    registerTripBookingRoutes(app, catalog_service, planning_service, sessions);
    registerAdminRoutes(app, catalog_service, planning_service, sessions);

    std::cout << "[Crow] Starting server on http://127.0.0.1:" << config.server_port << "\n";
    app.port(static_cast<uint16_t>(config.server_port)).multithreaded().run();
    
    return 0;
}
