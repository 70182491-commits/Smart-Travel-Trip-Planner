#ifndef SMART_TRAVEL_CATALOG_SERVICE_H
#define SMART_TRAVEL_CATALOG_SERVICE_H

#include "algorithms.h"
#include "database.h"
#include "graph.h"
#include "hash_table.h"
#include "models.h"

#include <mutex>
#include <string>
#include <vector>

struct CatalogQueryResult {
    bool success = false;
    std::string error;
    std::string algorithm_used;
    std::vector<Destination> destinations;
};

struct GraphOverview {
    size_t vertex_count = 0;
    size_t edge_count = 0;
    std::string graph_text;
    std::vector<int> bfs_order;
    std::vector<int> dfs_order;
    std::vector<std::string> bfs_names;
    std::vector<std::string> dfs_names;
    RouteRecommendation recommendation;
};

// Synchronizes MySQL destinations & travel_routes with C++ Hash Table & Graph,
// and exposes search, sort, route recommendation, favorites, and reviews.
class CatalogService {
public:
    explicit CatalogService(Database& db);

    // Reloads destinations and graph routes from MySQL (ensures Workbench edits sync live)
    bool reloadFromDb(std::string& out_error);

    // Search + Filter + Sort backed by Linear Search, Bubble Sort, and Merge Sort
    CatalogQueryResult searchDestinations(const std::string& keyword,
                                          int category_id,
                                          const std::string& sort_by,
                                          const std::string& order,
                                          const std::string& sort_algo = "merge");

    // Fast O(1) Hash Table lookup by ID or Name (with Binary Search fallback demo)
    bool findDestinationById(int destination_id, Destination& out_dest, std::string& out_source);
    bool findDestinationByName(const std::string& name, Destination& out_dest, std::string& out_method);

    // Graph algorithms: BFS, DFS, Dijkstra shortest path
    GraphOverview recommendRoute(int from_id, int to_id, const std::string& metric_name);
    std::string getHashTableSnapshot();
    std::string getGraphSnapshot();

    // Categories, Favorites, Reviews
    QueryResult getCategories();
    QueryResult getReviews(int destination_id);
    ExecResult addReview(int user_id, int destination_id, int rating,
                         const std::string& title, const std::string& comment);
    QueryResult getFavorites(int user_id);
    bool isFavorite(int user_id, int destination_id);
    ExecResult addFavorite(int user_id, int destination_id);
    ExecResult removeFavorite(int user_id, int destination_id);

    // Admin CRUD on destinations & categories
    ExecResult createDestination(const Destination& d);
    ExecResult updateDestination(const Destination& d);
    ExecResult deleteDestination(int destination_id);
    ExecResult createCategory(const std::string& name, const std::string& description, const std::string& icon);
    ExecResult deleteCategory(int category_id);

private:
    bool syncLocked(std::string& out_error);

    Database& db_;
    std::mutex mutex_;
    std::vector<Destination> cached_destinations_;
    DestinationHashTable hash_table_;
    TravelGraph graph_;
};

#endif // SMART_TRAVEL_CATALOG_SERVICE_H
