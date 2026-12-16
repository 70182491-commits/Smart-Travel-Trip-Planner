#include "controllers.h"

void registerDestinationRoutes(crow::SimpleApp& app,
                               CatalogService& catalog_service,
                               PlanningService& planning_service,
                               SessionManager& sessions) {
    // GET /api/categories
    CROW_ROUTE(app, "/api/categories").methods(crow::HTTPMethod::Get)(
        [&catalog_service]() {
            QueryResult q = catalog_service.getCategories();
            if (!q.success) return ApiHelpers::jsonError(500, q.error);

            crow::json::wvalue payload;
            crow::json::wvalue::list items;
            for (const DbRow& r : q.rows) {
                crow::json::wvalue c;
                c["category_id"]       = r.getInt("category_id");
                c["category_name"]     = r.getString("category_name");
                c["description"]       = r.getString("description");
                c["icon_name"]         = r.getString("icon_name");
                c["destination_count"] = r.getInt("destination_count");
                items.push_back(std::move(c));
            }
            payload["categories"] = std::move(items);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/destinations?q=...&category_id=...&sort_by=...&order=...&algo=...
    CROW_ROUTE(app, "/api/destinations").methods(crow::HTTPMethod::Get)(
        [&catalog_service](const crow::request& req) {
            std::string q      = req.url_params.get("q") ? req.url_params.get("q") : "";
            int category_id    = req.url_params.get("category_id") ? std::stoi(req.url_params.get("category_id")) : 0;
            std::string sort   = req.url_params.get("sort_by") ? req.url_params.get("sort_by") : "popularity";
            std::string order  = req.url_params.get("order") ? req.url_params.get("order") : "desc";
            std::string algo   = req.url_params.get("algo") ? req.url_params.get("algo") : "merge";

            CatalogQueryResult res = catalog_service.searchDestinations(q, category_id, sort, order, algo);
            if (!res.success) return ApiHelpers::jsonError(500, res.error);

            crow::json::wvalue payload;
            crow::json::wvalue::list list;
            for (const Destination& d : res.destinations) {
                list.push_back(ApiHelpers::destinationToJson(d));
            }
            payload["count"]          = static_cast<int>(res.destinations.size());
            payload["algorithm_used"] = res.algorithm_used;
            payload["destinations"]   = std::move(list);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/destinations/lookup?name=Paris (Hash Table + Binary Search lookup)
    CROW_ROUTE(app, "/api/destinations/lookup").methods(crow::HTTPMethod::Get)(
        [&catalog_service](const crow::request& req) {
            std::string name = req.url_params.get("name") ? req.url_params.get("name") : "";
            if (name.empty()) {
                return ApiHelpers::jsonError(400, "Query parameter 'name' is required.");
            }
            Destination dest;
            std::string method;
            if (!catalog_service.findDestinationByName(name, dest, method)) {
                return ApiHelpers::jsonError(404, "Destination '" + name + "' not found.");
            }
            crow::json::wvalue payload;
            payload["lookup_method"] = method;
            payload["destination"]   = ApiHelpers::destinationToJson(dest);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/destinations/<int>
    CROW_ROUTE(app, "/api/destinations/<int>").methods(crow::HTTPMethod::Get)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            Destination dest;
            std::string source_method;
            if (!catalog_service.findDestinationById(destination_id, dest, source_method)) {
                return ApiHelpers::jsonError(404, "Destination not found.");
            }

            bool is_fav = false;
            std::string token = Security::extractSessionToken(req);
            if (auto user = sessions.getSession(token)) {
                is_fav = catalog_service.isFavorite(user->user_id, destination_id);
                planning_service.recordAction(
                    user->user_id,
                    "VIEW_DESTINATION",
                    dest.name + ", " + dest.country,
                    "Lookup via " + source_method
                );
            }

            QueryResult qr = catalog_service.getReviews(destination_id);
            crow::json::wvalue::list reviews_json;
            if (qr.success) {
                for (const DbRow& r : qr.rows) {
                    crow::json::wvalue rv;
                    rv["review_id"]   = r.getInt("review_id");
                    rv["rating"]      = r.getInt("rating");
                    rv["title"]       = r.getString("title");
                    rv["comment"]     = r.getString("comment");
                    rv["author_name"] = r.getString("author_name");
                    rv["created_at"]  = r.getString("created_at");
                    reviews_json.push_back(std::move(rv));
                }
            }

            crow::json::wvalue payload;
            payload["lookup_method"] = source_method;
            payload["is_favorite"]   = is_fav;
            payload["destination"]   = ApiHelpers::destinationToJson(dest);
            payload["reviews"]       = std::move(reviews_json);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/routes/recommend?from=1&to=3&metric=cost
    CROW_ROUTE(app, "/api/routes/recommend").methods(crow::HTTPMethod::Get)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req) {
            int from_id = req.url_params.get("from") ? std::stoi(req.url_params.get("from")) : 1;
            int to_id   = req.url_params.get("to")   ? std::stoi(req.url_params.get("to"))   : 3;
            std::string metric = req.url_params.get("metric") ? req.url_params.get("metric") : "cost";

            GraphOverview ov = catalog_service.recommendRoute(from_id, to_id, metric);

            if (auto user = sessions.getSession(Security::extractSessionToken(req))) {
                planning_service.recordAction(
                    user->user_id,
                    "ROUTE_RECOMMEND",
                    "From #" + std::to_string(from_id) + " to #" + std::to_string(to_id),
                    "Dijkstra by " + metric
                );
            }

            crow::json::wvalue payload;
            payload["vertex_count"] = static_cast<int>(ov.vertex_count);
            payload["edge_count"]   = static_cast<int>(ov.edge_count);
            payload["graph_text"]   = ov.graph_text;

            crow::json::wvalue::list bfs_list;
            for (const std::string& n : ov.bfs_names) bfs_list.push_back(n);
            payload["bfs_traversal"] = std::move(bfs_list);

            crow::json::wvalue::list dfs_list;
            for (const std::string& n : ov.dfs_names) dfs_list.push_back(n);
            payload["dfs_traversal"] = std::move(dfs_list);

            const RouteRecommendation& rec = ov.recommendation;
            payload["recommendation"]["found"]             = rec.found;
            payload["recommendation"]["criterion"]         = rec.criterion;
            payload["recommendation"]["total_cost"]        = rec.total_cost;
            payload["recommendation"]["total_distance_km"] = rec.total_distance_km;
            payload["recommendation"]["total_hours"]       = rec.total_hours;

            crow::json::wvalue::list pnames;
            for (const std::string& pn : rec.path_names) pnames.push_back(pn);
            payload["recommendation"]["path_names"] = std::move(pnames);

            crow::json::wvalue::list legs_json;
            for (const RouteEdge& leg : rec.legs) {
                crow::json::wvalue lj;
                lj["source_id"]      = leg.source_id;
                lj["target_id"]      = leg.target_id;
                lj["source_name"]    = leg.source_name;
                lj["target_name"]    = leg.target_name;
                lj["distance_km"]    = leg.distance_km;
                lj["estimated_cost"] = leg.estimated_cost;
                lj["travel_hours"]   = leg.travel_hours;
                lj["transport_mode"] = leg.transport_mode;
                legs_json.push_back(std::move(lj));
            }
            payload["recommendation"]["legs"] = std::move(legs_json);

            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // GET /api/favorites
    CROW_ROUTE(app, "/api/favorites").methods(crow::HTTPMethod::Get)(
        [&catalog_service, &sessions](const crow::request& req) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            QueryResult q = catalog_service.getFavorites(user->user_id);
            if (!q.success) return ApiHelpers::jsonError(500, q.error);

            crow::json::wvalue payload;
            crow::json::wvalue::list items;
            for (const DbRow& r : q.rows) {
                crow::json::wvalue f;
                f["favorite_id"]      = r.getInt("favorite_id");
                f["destination_id"]   = r.getInt("destination_id");
                f["name"]             = r.getString("name");
                f["country"]          = r.getString("country");
                f["category_name"]    = r.getString("category_name");
                f["description"]      = r.getString("description");
                f["image_path"]       = r.getString("image_path");
                f["rating"]           = r.getDouble("rating");
                f["estimated_budget"] = r.getDouble("estimated_budget");
                f["popularity"]       = r.getInt("popularity");
                f["available_slots"]  = r.getInt("available_slots");
                items.push_back(std::move(f));
            }
            payload["favorites"] = std::move(items);
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/favorites/<int>
    CROW_ROUTE(app, "/api/favorites/<int>").methods(crow::HTTPMethod::Post)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            ExecResult r = catalog_service.addFavorite(user->user_id, destination_id);
            if (!r.success) return ApiHelpers::jsonError(400, r.error);

            planning_service.recordAction(user->user_id, "ADD_FAVORITE", "Destination #" + std::to_string(destination_id), "Added to favorites");
            crow::json::wvalue payload;
            payload["message"] = "Added to favorites.";
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );

    // DELETE /api/favorites/<int>
    CROW_ROUTE(app, "/api/favorites/<int>").methods(crow::HTTPMethod::Delete)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            ExecResult r = catalog_service.removeFavorite(user->user_id, destination_id);
            if (!r.success) return ApiHelpers::jsonError(400, r.error);

            planning_service.recordAction(user->user_id, "REMOVE_FAVORITE", "Destination #" + std::to_string(destination_id), "Removed from favorites");
            crow::json::wvalue payload;
            payload["message"] = "Removed from favorites.";
            return ApiHelpers::jsonOk(std::move(payload));
        }
    );

    // POST /api/destinations/<int>/reviews
    CROW_ROUTE(app, "/api/destinations/<int>/reviews").methods(crow::HTTPMethod::Post)(
        [&catalog_service, &planning_service, &sessions](const crow::request& req, int destination_id) {
            crow::response err;
            auto user = ApiHelpers::authenticate(req, sessions, err);
            if (!user.has_value()) return err;

            auto body = crow::json::load(req.body);
            if (!body) return ApiHelpers::jsonError(400, "Invalid JSON payload.");

            int rating          = body.has("rating")  ? static_cast<int>(body["rating"].i()) : 5;
            std::string title   = body.has("title")   ? std::string(body["title"].s()) : "";
            std::string comment = body.has("comment") ? std::string(body["comment"].s()) : "";

            ExecResult r = catalog_service.addReview(user->user_id, destination_id, rating, title, comment);
            if (!r.success) return ApiHelpers::jsonError(400, r.error);

            planning_service.recordAction(user->user_id, "ADD_REVIEW", "Destination #" + std::to_string(destination_id), title);
            crow::json::wvalue payload;
            payload["message"] = "Review saved.";
            return ApiHelpers::jsonOk(std::move(payload), 201);
        }
    );
}
