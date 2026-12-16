#include "controllers.h"

void registerAdminRoutes(crow::SimpleApp& app,
                         CatalogService& catalog_service,
                         PlanningService& planning_service,
                         SessionManager& sessions) {
    // POST /api/admin/destinations
    CROW_ROUTE(app, "/api/admin/destinations").methods(crow::HTTPMethod::Post)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            Destination d;
            d.category_id      = body.has("category_id") ? static_cast<int>(body["category_id"].i()) : 1;
            d.name             = body.has("name") ? std::string(body["name"].s()) : "";
            d.country          = body.has("country") ? std::string(body["country"].s()) : "";
            d.description      = body.has("description") ? std::string(body["description"].s()) : "";
            d.image_path       = body.has("image_path") ? std::string(body["image_path"].s()) : "/static/images/paris.jpg";
            d.rating           = body.has("rating") ? body["rating"].d() : 4.5;
            d.estimated_budget = body.has("estimated_budget") ? body["estimated_budget"].d() : 1200.0;
            d.popularity       = body.has("popularity") ? static_cast<int>(body["popularity"].i()) : 80;
            d.available_slots  = body.has("available_slots") ? static_cast<int>(body["available_slots"].i()) : 25;
            d.best_season      = body.has("best_season") ? std::string(body["best_season"].s()) : "Spring - Autumn";
            d.recommended_days = body.has("recommended_days") ? static_cast<int>(body["recommended_days"].i()) : 5;

            if (d.name.empty() || d.country.empty() || d.description.empty()) {
                return ApiHelpers::jsonError(400, "Name, country, and description are required.");
            }

            ExecResult res = catalog_service.createDestination(d);
            if (!res.success) return ApiHelpers::jsonError(400, res.error);

            planning_service.recordAction(admin->user_id, "ADMIN_ADD_DEST", d.name, "Added destination");
            crow::json::wvalue payload;
            payload["destination_id"] = static_cast<long long>(res.last_insert_id);
            payload["message"] = "Destination created and synced to Hash Table & Graph.";
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );

    // PUT /api/admin/destinations/<int>
    CROW_ROUTE(app, "/api/admin/destinations/<int>").methods(crow::HTTPMethod::Put)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            Destination d;
            std::string lookup_src;
            if (!catalog_service.findDestinationById(destination_id, d, lookup_src)) {
                return ApiHelpers::jsonError(404, "Destination not found.");
            }

            if (body.has("category_id"))      d.category_id      = static_cast<int>(body["category_id"].i());
            if (body.has("name"))             d.name             = std::string(body["name"].s());
            if (body.has("country"))          d.country          = std::string(body["country"].s());
            if (body.has("description"))      d.description      = std::string(body["description"].s());
            if (body.has("image_path"))       d.image_path       = std::string(body["image_path"].s());
            if (body.has("rating"))           d.rating           = body["rating"].d();
            if (body.has("estimated_budget")) d.estimated_budget = body["estimated_budget"].d();
            if (body.has("popularity"))       d.popularity       = static_cast<int>(body["popularity"].i());
            if (body.has("available_slots"))  d.available_slots  = static_cast<int>(body["available_slots"].i());
            if (body.has("best_season"))      d.best_season      = std::string(body["best_season"].s());
            if (body.has("recommended_days")) d.recommended_days = static_cast<int>(body["recommended_days"].i());

            ExecResult res = catalog_service.updateDestination(d);
            if (!res.success) return ApiHelpers::jsonError(400, res.error);

            planning_service.recordAction(admin->user_id, "ADMIN_UPDATE_DEST", d.name, "Updated destination #" + std::to_string(destination_id));
            crow::json::wvalue payload;
            payload["message"] = "Destination updated.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // DELETE /api/admin/destinations/<int>
    CROW_ROUTE(app, "/api/admin/destinations/<int>").methods(crow::HTTPMethod::Delete)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            ExecResult res = catalog_service.deleteDestination(destination_id);
            if (!res.success) return ApiHelpers::jsonError(400, res.error);

            planning_service.recordAction(admin->user_id, "ADMIN_DELETE_DEST", "#" + std::to_string(destination_id), "Deactivated destination");
            crow::json::wvalue payload;
            payload["message"] = "Destination removed from active catalog.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/admin/categories
    CROW_ROUTE(app, "/api/admin/categories").methods(crow::HTTPMethod::Post)(
        [&catalog_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            std::string name = body.has("category_name") ? std::string(body["category_name"].s()) : "";
            std::string desc = body.has("description") ? std::string(body["description"].s()) : "";
            std::string icon = body.has("icon_name") ? std::string(body["icon_name"].s()) : "compass";

            ExecResult res = catalog_service.createCategory(name, desc, icon);
            if (!res.success) return ApiHelpers::jsonError(400, res.error);

            crow::json::wvalue payload;
            payload["category_id"] = static_cast<long long>(res.last_insert_id);
            payload["message"]     = "Category created.";
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );

    // DELETE /api/admin/categories/<int>
    CROW_ROUTE(app, "/api/admin/categories/<int>").methods(crow::HTTPMethod::Delete)(
        [&catalog_service, &sessions](const crow::request& req, int category_id) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            ExecResult res = catalog_service.deleteCategory(category_id);
            if (!res.success) {
                return ApiHelpers::jsonError(409, "Cannot delete category (it may have linked destinations): " + res.error);
            }
            crow::json::wvalue payload;
            payload["message"] = "Category deleted.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/admin/customers
    CROW_ROUTE(app, "/api/admin/customers").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            QueryResult q = planning_service.getAllCustomers();
            if (!q.success) return ApiHelpers::jsonError(500, q.error);

            crow::json::wvalue::list items;
            for (const DbRow& r : q.rows) {
                crow::json::wvalue u;
                u["user_id"]       = r.getInt("user_id");
                u["full_name"]     = r.getString("full_name");
                u["email"]         = r.getString("email");
                u["phone"]         = r.getString("phone");
                u["city"]          = r.getString("city");
                u["country"]       = r.getString("country");
                u["is_active"]     = r.getInt("is_active") == 1;
                u["created_at"]    = r.getString("created_at");
                u["trip_count"]    = r.getInt("trip_count");
                u["booking_count"] = r.getInt("booking_count");
                items.push_back(std::move(u));
            }

            crow::json::wvalue payload;
            payload["customers"] = std::move(items);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/admin/bookings?status=all
    CROW_ROUTE(app, "/api/admin/bookings").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            std::string status = req.url_params.get("status") ? req.url_params.get("status") : "all";
            QueryResult q = planning_service.getAllBookings(status);
            if (!q.success) return ApiHelpers::jsonError(500, q.error);

            crow::json::wvalue::list items;
            for (const DbRow& r : q.rows) {
                crow::json::wvalue b;
                b["booking_id"]           = r.getInt("booking_id");
                b["booking_code"]         = r.getString("booking_code");
                b["customer_name"]        = r.getString("customer_name");
                b["email"]                = r.getString("email");
                b["destination_name"]     = r.getString("destination_name");
                b["trip_title"]           = r.getString("trip_title");
                b["departure_date"]       = r.getString("departure_date");
                b["return_date"]          = r.getString("return_date");
                b["travelers_count"]      = r.getInt("travelers_count");
                b["total_estimated_cost"] = r.getDouble("total_estimated_cost");
                b["booking_status"]       = r.getString("booking_status");
                b["queue_position"]       = r.isNull("queue_position") ? 0 : r.getInt("queue_position");
                b["requested_at"]         = r.getString("requested_at");
                b["processed_at"]         = r.getString("processed_at");
                items.push_back(std::move(b));
            }

            crow::json::wvalue payload;
            payload["bookings"] = std::move(items);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/admin/bookings/process-next (Dequeues oldest Pending booking in FIFO order)
    CROW_ROUTE(app, "/api/admin/bookings/process-next").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            BookingResult res = planning_service.processNextQueuedBooking();
            if (!res.success) return ApiHelpers::jsonError(res.status_code, res.error);

            planning_service.recordAction(admin->user_id, "PROCESS_QUEUE", res.booking.booking_code,
                                          "FIFO dequeued -> " + res.booking.booking_status);

            crow::json::wvalue payload;
            payload["processed_booking"]["booking_id"]       = res.booking.booking_id;
            payload["processed_booking"]["booking_code"]     = res.booking.booking_code;
            payload["processed_booking"]["booking_status"]   = res.booking.booking_status;
            payload["processed_booking"]["destination_name"] = res.booking.destination_name;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // PUT /api/admin/bookings/<int>/status
    CROW_ROUTE(app, "/api/admin/bookings/<int>/status").methods(crow::HTTPMethod::Put)(
        [&planning_service, &sessions](const crow::request& req, int booking_id) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body || !body.has("status")) return ApiHelpers::jsonError(400, "Missing 'status' field.");

            std::string status = std::string(body["status"].s());
            BookingResult res = planning_service.adminSetBookingStatus(booking_id, status);
            if (!res.success) return ApiHelpers::jsonError(res.status_code, res.error);

            planning_service.recordAction(admin->user_id, "ADMIN_BOOKING_STATUS", res.booking.booking_code, status);
            crow::json::wvalue payload;
            payload["booking_id"]     = res.booking.booking_id;
            payload["booking_code"]   = res.booking.booking_code;
            payload["booking_status"] = res.booking.booking_status;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/admin/reports
    CROW_ROUTE(app, "/api/admin/reports").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto admin = ApiHelpers::authenticateAdmin(req, sessions, err);
            if (!admin.has_value()) return err;

            QueryResult q_status = planning_service.getBookingStatusSummary();
            QueryResult q_top    = planning_service.getTopBookedDestinations();

            crow::json::wvalue::list status_list;
            if (q_status.success) {
                for (const DbRow& r : q_status.rows) {
                    crow::json::wvalue s;
                    s["booking_status"] = r.getString("booking_status");
                    s["total_count"]    = r.getInt("total_count");
                    s["total_value"]    = r.getDouble("total_value");
                    status_list.push_back(std::move(s));
                }
            }

            crow::json::wvalue::list top_list;
            if (q_top.success) {
                for (const DbRow& r : q_top.rows) {
                    crow::json::wvalue d;
                    d["destination_id"]  = r.getInt("destination_id");
                    d["name"]            = r.getString("name");
                    d["country"]         = r.getString("country");
                    d["available_slots"] = r.getInt("available_slots");
                    d["popularity"]      = r.getInt("popularity");
                    d["bookings_count"]  = r.getInt("bookings_count");
                    d["projected_total"] = r.getDouble("projected_total");
                    top_list.push_back(std::move(d));
                }
            }

            crow::json::wvalue payload;
            payload["status_summary"]   = std::move(status_list);
            payload["top_destinations"] = std::move(top_list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );
}
