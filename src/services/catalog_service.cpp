#include "catalog_service.h"
#include "security.h"

#include <algorithm>

CatalogService::CatalogService(Database& db)
    : db_(db), hash_table_(17) {}

bool CatalogService::syncLocked(std::string& out_error) {
    QueryResult q_dest = db_.executeSelect(
        "SELECT d.destination_id, d.category_id, c.category_name, d.name, d.country, "
        "       d.description, d.image_path, d.rating, d.estimated_budget, d.popularity, "
        "       d.available_slots, d.best_season, d.recommended_days, d.is_active "
        "FROM destinations d "
        "INNER JOIN categories c ON d.category_id = c.category_id "
        "WHERE d.is_active = 1 "
        "ORDER BY d.destination_id ASC"
    );
    if (!q_dest.success) {
        out_error = q_dest.error;
        return false;
    }

    QueryResult q_routes = db_.executeSelect(
        "SELECT r.route_id, r.source_destination_id, r.target_destination_id, "
        "       r.distance_km, r.estimated_cost, r.travel_hours, r.transport_mode, r.is_bidirectional "
        "FROM travel_routes r "
        "INNER JOIN destinations s ON r.source_destination_id = s.destination_id "
        "INNER JOIN destinations t ON r.target_destination_id = t.destination_id "
        "WHERE s.is_active = 1 AND t.is_active = 1 "
        "ORDER BY r.route_id ASC"
    );
    if (!q_routes.success) {
        out_error = q_routes.error;
        return false;
    }

    cached_destinations_.clear();
    hash_table_.clear();
    graph_.clear();

    for (const DbRow& row : q_dest.rows) {
        Destination d;
        d.destination_id   = static_cast<int>(row.getInt("destination_id"));
        d.category_id      = static_cast<int>(row.getInt("category_id"));
        d.category_name    = row.getString("category_name");
        d.name             = row.getString("name");
        d.country          = row.getString("country");
        d.description      = row.getString("description");
        d.image_path       = row.getString("image_path");
        d.rating           = row.getDouble("rating");
        d.estimated_budget = row.getDouble("estimated_budget");
        d.popularity       = static_cast<int>(row.getInt("popularity"));
        d.available_slots  = static_cast<int>(row.getInt("available_slots"));
        d.best_season      = row.getString("best_season");
        d.recommended_days = static_cast<int>(row.getInt("recommended_days", 5));
        d.is_active        = row.getInt("is_active", 1) == 1;

        cached_destinations_.push_back(d);
        hash_table_.indexDestination(d);
        graph_.addVertex(d.destination_id, d.name + ", " + d.country);
    }

    for (const DbRow& row : q_routes.rows) {
        RouteEdge edge;
        edge.route_id       = static_cast<int>(row.getInt("route_id"));
        edge.source_id      = static_cast<int>(row.getInt("source_destination_id"));
        edge.target_id      = static_cast<int>(row.getInt("target_destination_id"));
        edge.distance_km    = row.getDouble("distance_km");
        edge.estimated_cost = row.getDouble("estimated_cost");
        edge.travel_hours   = row.getDouble("travel_hours");
        edge.transport_mode = row.getString("transport_mode", "Flight");
        bool bidir = row.getInt("is_bidirectional", 1) == 1;
        graph_.addEdge(edge, bidir);
    }

    return true;
}

bool CatalogService::reloadFromDb(std::string& out_error) {
    std::lock_guard<std::mutex> lock(mutex_);
    return syncLocked(out_error);
}

CatalogQueryResult CatalogService::searchDestinations(
    const std::string& keyword,
    int category_id,
    const std::string& sort_by,
    const std::string& order,
    const std::string& sort_algo
) {
    std::lock_guard<std::mutex> lock(mutex_);
    CatalogQueryResult res;

    if (!syncLocked(res.error)) {
        return res;
    }

    // 1. Linear Search across destinations for keyword matching
    std::vector<Destination> filtered = TravelAlgorithms::linearSearchDestinations(cached_destinations_, keyword);

    // 2. Category filter
    if (category_id > 0) {
        std::vector<Destination> cat_only;
        for (const Destination& d : filtered) {
            if (d.category_id == category_id) {
                cat_only.push_back(d);
            }
        }
        filtered = std::move(cat_only);
    }

    // 3. Determine sort field & direction
    DestinationSortBy field = DestinationSortBy::Popularity;
    std::string sb = TravelAlgorithms::toLowerCopy(sort_by);
    if (sb == "rating") field = DestinationSortBy::Rating;
    else if (sb == "budget" || sb == "estimated_budget") field = DestinationSortBy::EstimatedBudget;
    else if (sb == "name") field = DestinationSortBy::Name;
    else if (sb == "id") field = DestinationSortBy::Id;

    bool asc = (TravelAlgorithms::toLowerCopy(order) == "asc");
    if (sort_by.empty()) {
        field = DestinationSortBy::Popularity;
        asc = false;
    }

    // 4. Sort using Bubble Sort or Merge Sort
    std::string algo = TravelAlgorithms::toLowerCopy(sort_algo);
    if (algo == "bubble") {
        TravelAlgorithms::bubbleSortDestinations(filtered, field, asc);
        res.algorithm_used = "Linear Search + Bubble Sort";
    } else {
        TravelAlgorithms::mergeSortDestinations(filtered, field, asc);
        res.algorithm_used = "Linear Search + Merge Sort";
    }

    res.destinations = std::move(filtered);
    res.success = true;
    return res;
}

bool CatalogService::findDestinationById(int destination_id, Destination& out_dest, std::string& out_source) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string err;
    syncLocked(err);

    if (hash_table_.searchById(destination_id, out_dest)) {
        out_source = "DestinationHashTable (O(1) average lookup)";
        return true;
    }
    return false;
}

bool CatalogService::findDestinationByName(const std::string& name, Destination& out_dest, std::string& out_method) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string err;
    syncLocked(err);

    if (hash_table_.searchByName(name, out_dest)) {
        out_method = "DestinationHashTable (separate chaining)";
        return true;
    }

    // Also demonstrate Merge Sort + Binary Search on sorted destination names
    std::vector<Destination> sorted = cached_destinations_;
    TravelAlgorithms::mergeSortDestinations(sorted, DestinationSortBy::Name, true);
    int idx = TravelAlgorithms::binarySearchDestinationByName(sorted, name);
    if (idx >= 0) {
        out_dest = sorted[idx];
        out_method = "Merge Sort + Binary Search";
        return true;
    }
    return false;
}

GraphOverview CatalogService::recommendRoute(int from_id, int to_id, const std::string& metric_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string err;
    syncLocked(err);

    RouteMetric metric = RouteMetric::Cost;
    std::string m = TravelAlgorithms::toLowerCopy(metric_name);
    if (m == "distance") metric = RouteMetric::Distance;
    else if (m == "time" || m == "hours") metric = RouteMetric::Time;

    GraphOverview ov;
    ov.vertex_count = graph_.vertexCount();
    ov.edge_count = graph_.edgeCount();
    ov.graph_text = graph_.displayGraph();
    ov.bfs_order = graph_.bfs(from_id);
    ov.dfs_order = graph_.dfs(from_id);
    for (int vid : ov.bfs_order) ov.bfs_names.push_back(graph_.getVertexName(vid));
    for (int vid : ov.dfs_order) ov.dfs_names.push_back(graph_.getVertexName(vid));
    ov.recommendation = graph_.dijkstraShortestPath(from_id, to_id, metric);
    return ov;
}

std::string CatalogService::getHashTableSnapshot() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string err;
    syncLocked(err);
    return hash_table_.displayEntries();
}

std::string CatalogService::getGraphSnapshot() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string err;
    syncLocked(err);
    return graph_.displayGraph();
}

QueryResult CatalogService::getCategories() {
    return db_.executeSelect(
        "SELECT c.category_id, c.category_name, c.description, c.icon_name, "
        "       COUNT(d.destination_id) AS destination_count "
        "FROM categories c "
        "LEFT JOIN destinations d ON c.category_id = d.category_id AND d.is_active = 1 "
        "GROUP BY c.category_id, c.category_name, c.description, c.icon_name "
        "ORDER BY c.category_name ASC"
    );
}

QueryResult CatalogService::getReviews(int destination_id) {
    return db_.executeSelect(
        "SELECT r.review_id, r.rating, r.title, r.comment, r.created_at, u.full_name AS author_name "
        "FROM reviews r "
        "INNER JOIN users u ON r.user_id = u.user_id "
        "WHERE r.destination_id = ? "
        "ORDER BY r.created_at DESC",
        { DbParam::fromInt(destination_id) }
    );
}

ExecResult CatalogService::addReview(int user_id, int destination_id, int rating,
                                     const std::string& title, const std::string& comment) {
    ExecResult res;
    if (rating < 1 || rating > 5) {
        res.error = "Rating must be between 1 and 5.";
        return res;
    }
    std::string t = Security::trim(title);
    std::string c = Security::trim(comment);
    if (t.empty() || c.empty()) {
        res.error = "Review title and comment are required.";
        return res;
    }

    return db_.executeModify(
        "INSERT INTO reviews (user_id, destination_id, rating, title, comment) "
        "VALUES (?, ?, ?, ?, ?) "
        "ON DUPLICATE KEY UPDATE rating = VALUES(rating), title = VALUES(title), comment = VALUES(comment)",
        {
            DbParam::fromInt(user_id),
            DbParam::fromInt(destination_id),
            DbParam::fromInt(rating),
            DbParam::fromString(t),
            DbParam::fromString(c)
        }
    );
}

QueryResult CatalogService::getFavorites(int user_id) {
    return db_.executeSelect(
        "SELECT f.favorite_id, f.created_at, d.destination_id, d.name, d.country, "
        "       c.category_name, d.description, d.image_path, d.rating, "
        "       d.estimated_budget, d.popularity, d.available_slots "
        "FROM favorites f "
        "INNER JOIN destinations d ON f.destination_id = d.destination_id "
        "INNER JOIN categories c ON d.category_id = c.category_id "
        "WHERE f.user_id = ? AND d.is_active = 1 "
        "ORDER BY f.created_at DESC",
        { DbParam::fromInt(user_id) }
    );
}

bool CatalogService::isFavorite(int user_id, int destination_id) {
    QueryResult q = db_.executeSelect(
        "SELECT favorite_id FROM favorites WHERE user_id = ? AND destination_id = ?",
        { DbParam::fromInt(user_id), DbParam::fromInt(destination_id) }
    );
    return q.success && !q.rows.empty();
}

ExecResult CatalogService::addFavorite(int user_id, int destination_id) {
    return db_.executeModify(
        "INSERT IGNORE INTO favorites (user_id, destination_id) VALUES (?, ?)",
        { DbParam::fromInt(user_id), DbParam::fromInt(destination_id) }
    );
}

ExecResult CatalogService::removeFavorite(int user_id, int destination_id) {
    return db_.executeModify(
        "DELETE FROM favorites WHERE user_id = ? AND destination_id = ?",
        { DbParam::fromInt(user_id), DbParam::fromInt(destination_id) }
    );
}

ExecResult CatalogService::createDestination(const Destination& d) {
    ExecResult res = db_.executeModify(
        "INSERT INTO destinations (category_id, name, country, description, image_path, "
        "                          rating, estimated_budget, popularity, available_slots, best_season, recommended_days) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
        {
            DbParam::fromInt(d.category_id),
            DbParam::fromString(Security::trim(d.name)),
            DbParam::fromString(Security::trim(d.country)),
            DbParam::fromString(Security::trim(d.description)),
            DbParam::fromString(d.image_path.empty() ? "/static/images/paris.jpg" : Security::trim(d.image_path)),
            DbParam::fromDouble(d.rating),
            DbParam::fromDouble(d.estimated_budget),
            DbParam::fromInt(d.popularity),
            DbParam::fromInt(d.available_slots),
            DbParam::fromString(Security::trim(d.best_season)),
            DbParam::fromInt(d.recommended_days > 0 ? d.recommended_days : 5)
        }
    );
    if (res.success) {
        std::string err;
        reloadFromDb(err);
    }
    return res;
}

ExecResult CatalogService::updateDestination(const Destination& d) {
    ExecResult res = db_.executeModify(
        "UPDATE destinations "
        "SET category_id = ?, name = ?, country = ?, description = ?, image_path = ?, "
        "    rating = ?, estimated_budget = ?, popularity = ?, available_slots = ?, "
        "    best_season = ?, recommended_days = ? "
        "WHERE destination_id = ?",
        {
            DbParam::fromInt(d.category_id),
            DbParam::fromString(Security::trim(d.name)),
            DbParam::fromString(Security::trim(d.country)),
            DbParam::fromString(Security::trim(d.description)),
            DbParam::fromString(Security::trim(d.image_path)),
            DbParam::fromDouble(d.rating),
            DbParam::fromDouble(d.estimated_budget),
            DbParam::fromInt(d.popularity),
            DbParam::fromInt(d.available_slots),
            DbParam::fromString(Security::trim(d.best_season)),
            DbParam::fromInt(d.recommended_days > 0 ? d.recommended_days : 5),
            DbParam::fromInt(d.destination_id)
        }
    );
    if (res.success) {
        std::string err;
        reloadFromDb(err);
    }
    return res;
}

ExecResult CatalogService::deleteDestination(int destination_id) {
    // Soft-delete when referenced by existing trips/bookings, or delete cleanly
    ExecResult res = db_.executeModify(
        "UPDATE destinations SET is_active = 0 WHERE destination_id = ?",
        { DbParam::fromInt(destination_id) }
    );
    if (res.success) {
        std::string err;
        reloadFromDb(err);
    }
    return res;
}

ExecResult CatalogService::createCategory(const std::string& name, const std::string& description, const std::string& icon) {
    std::string clean_name = Security::trim(name);
    if (clean_name.empty()) {
        ExecResult r;
        r.error = "Category name is required.";
        return r;
    }
    return db_.executeModify(
        "INSERT INTO categories (category_name, description, icon_name) VALUES (?, ?, ?)",
        {
            DbParam::fromString(clean_name),
            DbParam::fromString(Security::trim(description)),
            DbParam::fromString(icon.empty() ? "compass" : Security::trim(icon))
        }
    );
}

ExecResult CatalogService::deleteCategory(int category_id) {
    return db_.executeModify(
        "DELETE FROM categories WHERE category_id = ?",
        { DbParam::fromInt(category_id) }
    );
}
