#ifndef SMART_TRAVEL_GRAPH_H
#define SMART_TRAVEL_GRAPH_H

#include "models.h"

#include <string>
#include <unordered_map>
#include <vector>

// Metric used as edge weight in Dijkstra shortest-path route recommendations.
enum class RouteMetric {
    Cost,
    Distance,
    Time
};

// Weighted adjacency-list Graph representing destinations as vertices
// and travel connections (flights/trains/etc.) as weighted edges.
class TravelGraph {
public:
    TravelGraph() = default;

    void clear();
    bool hasVertex(int destination_id) const;
    size_t vertexCount() const;
    size_t edgeCount() const;

    // Core Graph operations
    void addVertex(int destination_id, const std::string& name);
    bool addEdge(const RouteEdge& edge, bool bidirectional = true);
    std::string displayGraph() const;

    // Graph traversal algorithms
    std::vector<int> bfs(int start_id) const;
    std::vector<int> dfs(int start_id) const;

    // Shortest-path route recommendation using Dijkstra's algorithm
    RouteRecommendation dijkstraShortestPath(
        int start_id,
        int target_id,
        RouteMetric metric = RouteMetric::Cost
    ) const;

    std::string getVertexName(int destination_id) const;
    std::vector<RouteEdge> getNeighbors(int destination_id) const;

private:
    void dfsHelper(int current_id,
                   std::unordered_map<int, bool>& visited,
                   std::vector<int>& order) const;
    static double getEdgeWeight(const RouteEdge& edge, RouteMetric metric);
    static std::string metricToString(RouteMetric metric);

    std::unordered_map<int, std::string> vertices_;
    std::unordered_map<int, std::vector<RouteEdge>> adj_;
    size_t edge_count_ = 0;
};

#endif // SMART_TRAVEL_GRAPH_H
