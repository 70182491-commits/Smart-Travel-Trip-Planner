#include "controllers.h"

void registerTripBookingRoutes(crow::SimpleApp& app,
                               CatalogService& catalog_service,
                               PlanningService& planning_service,
                               SessionManager& sessions) {
    // POST /api/budget/calculate
    CROW_ROUTE(app, "/api/budget/calculate").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req) {
            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            int dest_id       = body.has("destination_id") ? static_cast<int>(body["destination_id"].i()) : 0;
            int days          = body.has("days") ? static_cast<int>(body["days"].i()) : 5;
            int travelers     = body.has("travelers") ? static_cast<int>(body["travelers"].i()) : 1;
            std::string tier  = body.has("accommodation_tier") ? std::string(body["accommodation_tier"].s()) : "standard";
            std::string mode  = body.has("transport_mode") ? std::string(body["transport_mode"].s()) : "flight";
            double other_cost = body.has("other_expenses") ? body["other_expenses"].d() : 0.0;

            BudgetBreakdown b = planning_service.calculateBudget(dest_id, days, travelers, tier, mode, other_cost);
            if (!b.valid) return ApiHelpers::jsonError(400, b.error);

            if (auto user = sessions.getSession(Security::extractSessionToken(req))) {
                planning_service.recordAction(user->user_id, "CALCULATE_BUDGET", b.destination_name,
                                              "Total estimated $" + std::to_string(static_cast<int>(b.total)));
            }

            crow::json::wvalue payload;
            payload["destination_id"]   = b.destination_id;
            payload["destination_name"] = b.destination_name;
            payload["days"]             = b.days;
            payload["travelers"]        = b.travelers;
            payload["transportation"]   = b.transportation;
            payload["accommodation"]    = b.accommodation;
            payload["food"]             = b.food;
            payload["activities"]       = b.activities;
            payload["other"]            = b.other;
            payload["total"]            = b.total;
            payload["per_person"]       = b.per_person;
            payload["per_day"]          = b.per_day;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/trips?status=...&q=...
    CROW_ROUTE(app, "/api/trips").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            std::string status  = req.url_params.get("status") ? req.url_params.get("status") : "all";
            std::string keyword = req.url_params.get("q") ? req.url_params.get("q") : "";
            std::string snapshot;

            auto trips = planning_service.getUserTrips(user->user_id, status, keyword, snapshot);

            crow::json::wvalue payload;
            crow::json::wvalue::list list;
            for (const TripRecord& t : trips) {
                list.push_back(ApiHelpers::tripToJson(t));
            }
            payload["linked_list_snapshot"] = snapshot;
            payload["trips"]                = std::move(list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/trips
    CROW_ROUTE(app, "/api/trips").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            TripCreateInput input;
            input.destination_id     = body.has("destination_id") ? static_cast<int>(body["destination_id"].i()) : 0;
            input.trip_title         = body.has("trip_title") ? std::string(body["trip_title"].s()) : "";
            input.departure_date     = body.has("departure_date") ? std::string(body["departure_date"].s()) : "";
            input.return_date        = body.has("return_date") ? std::string(body["return_date"].s()) : "";
            input.num_travelers      = body.has("num_travelers") ? static_cast<int>(body["num_travelers"].i()) : 1;
            input.preferences        = body.has("preferences") ? std::string(body["preferences"].s()) : "";
            input.estimated_budget   = body.has("estimated_budget") ? body["estimated_budget"].d() : 0.0;
            input.transport_cost     = body.has("transport_cost") ? body["transport_cost"].d() : 0.0;
            input.accommodation_cost = body.has("accommodation_cost") ? body["accommodation_cost"].d() : 0.0;
            input.food_cost          = body.has("food_cost") ? body["food_cost"].d() : 0.0;
            input.activities_cost    = body.has("activities_cost") ? body["activities_cost"].d() : 0.0;
            input.other_cost         = body.has("other_cost") ? body["other_cost"].d() : 0.0;

            TripResult res = planning_service.createTrip(user->user_id, input);
            if (!res.success) return ApiHelpers::jsonError(res.status_code, res.error);

            crow::json::wvalue payload;
            payload["trip"] = ApiHelpers::tripToJson(res.trip);
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );

    // GET /api/trips/<int>
    CROW_ROUTE(app, "/api/trips/<int>").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req, int trip_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            TripRecord trip;
            if (!planning_service.getTripByIdForUser(user->user_id, user->role, trip_id, trip)) {
                return ApiHelpers::jsonError(404, "Trip not found or access denied.");
            }

            QueryResult q_it = planning_service.getTripItineraries(trip_id);
            crow::json::wvalue::list it_list;
            if (q_it.success) {
                for (const DbRow& r : q_it.rows) {
                    crow::json::wvalue item;
                    item["itinerary_id"]         = r.getInt("itinerary_id");
                    item["day_number"]           = r.getInt("day_number");
                    item["time_slot"]            = r.getString("time_slot");
                    item["activity_title"]       = r.getString("activity_title");
                    item["activity_description"] = r.getString("activity_description");
                    item["estimated_cost"]       = r.getDouble("estimated_cost");
                    it_list.push_back(std::move(item));
                }
            }

            crow::json::wvalue payload;
            payload["trip"]        = ApiHelpers::tripToJson(trip);
            payload["itineraries"] = std::move(it_list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // DELETE /api/trips/<int>
    CROW_ROUTE(app, "/api/trips/<int>").methods(crow::HTTPMethod::Delete)(
        [&planning_service, &sessions](const crow::request& req, int trip_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            ExecResult res = planning_service.deleteTrip(user->user_id, user->role, trip_id);
            if (!res.success) return ApiHelpers::jsonError(404, res.error);

            crow::json::wvalue payload;
            payload["message"] = "Trip deleted.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/bookings/availability?destination_id=1&travelers=2
    CROW_ROUTE(app, "/api/bookings/availability").methods(crow::HTTPMethod::Get)(
        [&planning_service](const crow::request& req) {
            int dest_id   = req.url_params.get("destination_id") ? std::stoi(req.url_params.get("destination_id")) : 0;
            int travelers = req.url_params.get("travelers") ? std::stoi(req.url_params.get("travelers")) : 1;

            int slots = 0;
            std::string dest_name;
            bool available = planning_service.checkDestinationAvailability(dest_id, travelers, slots, dest_name);

            crow::json::wvalue payload;
            payload["destination_id"]   = dest_id;
            payload["destination_name"] = dest_name;
            payload["requested_slots"]  = travelers;
            payload["available_slots"]  = slots;
            payload["available"]        = available;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/bookings (Customer sees only their own bookings)
    CROW_ROUTE(app, "/api/bookings").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            QueryResult q = planning_service.getUserBookings(user->user_id);
            if (!q.success) return ApiHelpers::jsonError(500, q.error);

            crow::json::wvalue::list items;
            for (const DbRow& r : q.rows) {
                crow::json::wvalue b;
                b["booking_id"]           = r.getInt("booking_id");
                b["booking_code"]         = r.getString("booking_code");
                b["trip_id"]              = r.getInt("trip_id");
                b["destination_id"]       = r.getInt("destination_id");
                b["destination_name"]     = r.getString("destination_name");
                b["country"]              = r.getString("country");
                b["image_path"]           = r.getString("image_path");
                b["trip_title"]           = r.getString("trip_title");
                b["departure_date"]       = r.getString("departure_date");
                b["return_date"]          = r.getString("return_date");
                b["travelers_count"]      = r.getInt("travelers_count");
                b["total_estimated_cost"] = r.getDouble("total_estimated_cost");
                b["booking_status"]       = r.getString("booking_status");
                b["queue_position"]       = r.isNull("queue_position") ? 0 : r.getInt("queue_position");
                b["special_requests"]     = r.getString("special_requests");
                b["requested_at"]         = r.getString("requested_at");
                b["processed_at"]         = r.getString("processed_at");
                b["cancelled_at"]         = r.getString("cancelled_at");
                items.push_back(std::move(b));
            }

            crow::json::wvalue payload;
            payload["bookings"] = std::move(items);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/bookings (Submits academic booking request into FIFO BookingQueue)
    CROW_ROUTE(app, "/api/bookings").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            int trip_id = body.has("trip_id") ? static_cast<int>(body["trip_id"].i()) : 0;
            std::string notes = body.has("special_requests") ? std::string(body["special_requests"].s()) : "";

            BookingResult res = planning_service.submitBooking(user->user_id, trip_id, notes);
            if (!res.success) return ApiHelpers::jsonError(res.status_code, res.error);

            crow::json::wvalue payload;
            payload["disclaimer"]                      = "Academic booking simulator only. No real flight/hotel reservation or payment is made.";
            payload["booking"]["booking_id"]           = res.booking.booking_id;
            payload["booking"]["booking_code"]         = res.booking.booking_code;
            payload["booking"]["booking_status"]       = res.booking.booking_status;
            payload["booking"]["destination_name"]     = res.booking.destination_name;
            payload["booking"]["travelers_count"]      = res.booking.travelers_count;
            payload["booking"]["total_estimated_cost"] = res.booking.total_estimated_cost;
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );

    // GET /api/bookings/queue (Live FIFO Queue view)
    CROW_ROUTE(app, "/api/bookings/queue").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            std::string queue_text;
            auto items = planning_service.getQueueSnapshot(queue_text);

            crow::json::wvalue::list q_list;
            for (const BookingRequest& r : items) {
                crow::json::wvalue b;
                b["booking_id"]       = r.booking_id;
                b["booking_code"]     = r.booking_code;
                b["destination_name"] = r.destination_name;
                b["customer_name"]    = (user->role == "admin" || r.user_id == user->user_id) ? r.customer_name : "Customer";
                b["travelers_count"]  = r.travelers_count;
                b["booking_status"]   = r.booking_status;
                b["requested_at"]     = r.requested_at;
                q_list.push_back(std::move(b));
            }

            crow::json::wvalue payload;
            payload["queue_size"]     = static_cast<int>(items.size());
            payload["queue_snapshot"] = queue_text;
            payload["queue"]          = std::move(q_list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/bookings/<string> (Lookup booking confirmation details by booking_code)
    CROW_ROUTE(app, "/api/bookings/<string>").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req, const std::string& booking_code) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            QueryResult q = planning_service.getBookingByCode(user->user_id, user->role, booking_code);
            if (!q.success || q.rows.empty()) {
                return ApiHelpers::jsonError(404, "Booking not found or access denied.");
            }

            const DbRow& r = q.rows[0];
            crow::json::wvalue payload;
            payload["disclaimer"] = "Academic simulation confirmation. Not a commercial ticket.";
            payload["booking"]["booking_id"]           = r.getInt("booking_id");
            payload["booking"]["booking_code"]         = r.getString("booking_code");
            payload["booking"]["customer_name"]        = r.getString("customer_name");
            payload["booking"]["email"]                = r.getString("email");
            payload["booking"]["trip_id"]              = r.getInt("trip_id");
            payload["booking"]["trip_title"]           = r.getString("trip_title");
            payload["booking"]["departure_date"]       = r.getString("departure_date");
            payload["booking"]["return_date"]          = r.getString("return_date");
            payload["booking"]["destination_name"]     = r.getString("destination_name");
            payload["booking"]["country"]              = r.getString("country");
            payload["booking"]["image_path"]           = r.getString("image_path");
            payload["booking"]["travelers_count"]      = r.getInt("travelers_count");
            payload["booking"]["total_estimated_cost"] = r.getDouble("total_estimated_cost");
            payload["booking"]["booking_status"]       = r.getString("booking_status");
            payload["booking"]["special_requests"]     = r.getString("special_requests");
            payload["booking"]["requested_at"]         = r.getString("requested_at");
            payload["booking"]["processed_at"]         = r.getString("processed_at");
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/bookings/<int>/cancel
    CROW_ROUTE(app, "/api/bookings/<int>/cancel").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req, int booking_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            BookingResult res = planning_service.cancelBooking(user->user_id, user->role, booking_id);
            if (!res.success) return ApiHelpers::jsonError(res.status_code, res.error);

            crow::json::wvalue payload;
            payload["booking_id"]     = res.booking.booking_id;
            payload["booking_code"]   = res.booking.booking_code;
            payload["booking_status"] = res.booking.booking_status;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/actions/history (LIFO ActionStack)
    CROW_ROUTE(app, "/api/actions/history").methods(crow::HTTPMethod::Get)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            std::string stack_text;
            auto actions = planning_service.getUserActions(user->user_id, stack_text);

            crow::json::wvalue::list list;
            for (const UserAction& a : actions) {
                crow::json::wvalue aj;
                aj["action_type"]  = a.action_type;
                aj["target_label"] = a.target_label;
                aj["details"]      = a.details;
                aj["timestamp"]    = a.timestamp;
                list.push_back(std::move(aj));
            }

            crow::json::wvalue payload;
            payload["stack_snapshot"] = stack_text;
            payload["actions"]        = std::move(list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/actions/pop (Pop most recent action from ActionStack)
    CROW_ROUTE(app, "/api/actions/pop").methods(crow::HTTPMethod::Post)(
        [&planning_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            UserAction popped;
            if (!planning_service.popUserAction(user->user_id, popped)) {
                return ApiHelpers::jsonError(404, "Action stack is empty.");
            }
            crow::json::wvalue payload;
            payload["popped"]["action_type"]  = popped.action_type;
            payload["popped"]["target_label"] = popped.target_label;
            payload["popped"]["details"]      = popped.details;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/ds/inspect (Live teacher/viva Data Structures inspection endpoint)
    CROW_ROUTE(app, "/api/ds/inspect").methods(crow::HTTPMethod::Get)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req) {
            int uid = 0;
            if (auto user = sessions.getSession(Security::extractSessionToken(req))) {
                uid = user->user_id;
            }
            std::string list_txt, queue_txt, stack_txt;
            if (uid > 0) {
                planning_service.getUserTrips(uid, "all", "", list_txt);
                planning_service.getUserActions(uid, stack_txt);
            } else {
                list_txt = "(Log in to inspect per-user TripLinkedList)";
                stack_txt = "(Log in to inspect per-user ActionStack)";
            }
            planning_service.getQueueSnapshot(queue_txt);

            crow::json::wvalue payload;
            payload["graph"]       = catalog_service.getGraphSnapshot();
            payload["hash_table"]  = catalog_service.getHashTableSnapshot();
            payload["linked_list"] = list_txt;
            payload["queue"]       = queue_txt;
            payload["stack"]       = stack_txt;
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );
}
