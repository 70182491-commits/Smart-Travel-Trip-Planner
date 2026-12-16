#include "graph.h"

#include <algorithm>
#include <iomanip>
#include <limits>
#include <queue>
#include <sstream>

void TravelGraph::clear() {
    vertices_.clear();
    adj_.clear();
    edge_count_ = 0;
}

bool TravelGraph::hasVertex(int destination_id) const {
    return vertices_.find(destination_id) != vertices_.end();
}

size_t TravelGraph::vertexCount() const {
    return vertices_.size();
}

size_t TravelGraph::edgeCount() const {
    return edge_count_;
}

void TravelGraph::addVertex(int destination_id, const std::string& name) {
    vertices_[destination_id] = name;
    // Ensure adjacency entry exists even for isolated vertices
    adj_[destination_id];
}

bool TravelGraph::addEdge(const RouteEdge& edge, bool bidirectional) {
    if (!hasVertex(edge.source_id) || !hasVertex(edge.target_id) || edge.source_id == edge.target_id) {
        return false;
    }

    RouteEdge forward = edge;
    if (forward.source_name.empty()) forward.source_name = getVertexName(edge.source_id);
    if (forward.target_name.empty()) forward.target_name = getVertexName(edge.target_id);
    adj_[edge.source_id].push_back(forward);
    ++edge_count_;

    if (bidirectional) {
        RouteEdge reverse = forward;
        reverse.source_id = forward.target_id;
        reverse.target_id = forward.source_id;
        reverse.source_name = forward.target_name;
        reverse.target_name = forward.source_name;
        adj_[reverse.source_id].push_back(reverse);
        ++edge_count_;
    }
    return true;
}

std::string TravelGraph::getVertexName(int destination_id) const {
    auto it = vertices_.find(destination_id);
    return (it != vertices_.end()) ? it->second : ("Destination #" + std::to_string(destination_id));
}

std::vector<RouteEdge> TravelGraph::getNeighbors(int destination_id) const {
    auto it = adj_.find(destination_id);
    if (it == adj_.end()) return {};
    return it->second;
}

std::string TravelGraph::displayGraph() const {
    std::ostringstream oss;
    oss << "TravelGraph (" << vertices_.size() << " vertices, " << edge_count_ << " directed edges):\n";

    std::vector<int> ids;
    ids.reserve(vertices_.size());
    for (const auto& kv : vertices_) {
        ids.push_back(kv.first);
    }
    std::sort(ids.begin(), ids.end());

    oss << std::fixed << std::setprecision(2);
    for (int id : ids) {
        oss << "  [" << id << "] " << getVertexName(id) << " -> ";
        auto it = adj_.find(id);
        if (it == adj_.end() || it->second.empty()) {
            oss << "(no outgoing routes)\n";
            continue;
        }
        for (size_t i = 0; i < it->second.size(); ++i) {
            const RouteEdge& e = it->second[i];
            if (i > 0) oss << " | ";
            oss << e.target_name << " (" << e.transport_mode
                << ", $" << e.estimated_cost
                << ", " << e.distance_km << "km"
                << ", " << e.travel_hours << "h)";
        }
        oss << "\n";
    }
    return oss.str();
}

std::vector<int> TravelGraph::bfs(int start_id) const {
    std::vector<int> order;
    if (!hasVertex(start_id)) return order;

    std::unordered_map<int, bool> visited;
    std::queue<int> q;

    visited[start_id] = true;
    q.push(start_id);

    while (!q.empty()) {
        int current = q.front();
        q.pop();
        order.push_back(current);

        auto it = adj_.find(current);
        if (it == adj_.end()) continue;

        for (const RouteEdge& edge : it->second) {
            if (!visited[edge.target_id]) {
                visited[edge.target_id] = true;
                q.push(edge.target_id);
            }
        }
    }
    return order;
}

void TravelGraph::dfsHelper(int current_id,
                            std::unordered_map<int, bool>& visited,
                            std::vector<int>& order) const {
    visited[current_id] = true;
    order.push_back(current_id);

    auto it = adj_.find(current_id);
    if (it == adj_.end()) return;

    for (const RouteEdge& edge : it->second) {
        if (!visited[edge.target_id]) {
            dfsHelper(edge.target_id, visited, order);
        }
    }
}

std::vector<int> TravelGraph::dfs(int start_id) const {
    std::vector<int> order;
    if (!hasVertex(start_id)) return order;

    std::unordered_map<int, bool> visited;
    dfsHelper(start_id, visited, order);
    return order;
}

double TravelGraph::getEdgeWeight(const RouteEdge& edge, RouteMetric metric) {
    switch (metric) {
        case RouteMetric::Cost:     return edge.estimated_cost;
        case RouteMetric::Distance: return edge.distance_km;
        case RouteMetric::Time:     return edge.travel_hours;
    }
    return edge.estimated_cost;
}

std::string TravelGraph::metricToString(RouteMetric metric) {
    switch (metric) {
        case RouteMetric::Cost:     return "cost";
        case RouteMetric::Distance: return "distance";
        case RouteMetric::Time:     return "time";
    }
    return "cost";
}

RouteRecommendation TravelGraph::dijkstraShortestPath(
    int start_id,
    int target_id,
    RouteMetric metric
) const {
    RouteRecommendation result;
    result.criterion = metricToString(metric);

    if (!hasVertex(start_id) || !hasVertex(target_id)) {
        return result;
    }

    if (start_id == target_id) {
        result.found = true;
        result.path_ids.push_back(start_id);
        result.path_names.push_back(getVertexName(start_id));
        return result;
    }

    const double INF = std::numeric_limits<double>::infinity();
    std::unordered_map<int, double> dist;
    std::unordered_map<int, int> parent_id;
    std::unordered_map<int, RouteEdge> parent_edge;

    for (const auto& kv : vertices_) {
        dist[kv.first] = INF;
    }
    dist[start_id] = 0.0;

    // Min-heap storing (accumulated_weight, vertex_id)
    using QueueEntry = std::pair<double, int>;
    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> pq;
    pq.push({0.0, start_id});

    while (!pq.empty()) {
        auto [current_dist, u] = pq.top();
        pq.pop();

        if (current_dist > dist[u]) continue;
        if (u == target_id) break;

        auto it = adj_.find(u);
        if (it == adj_.end()) continue;

        for (const RouteEdge& edge : it->second) {
            double weight = getEdgeWeight(edge, metric);
            double candidate = current_dist + weight;
            if (candidate < dist[edge.target_id]) {
                dist[edge.target_id] = candidate;
                parent_id[edge.target_id] = u;
                parent_edge[edge.target_id] = edge;
                pq.push({candidate, edge.target_id});
            }
        }
    }

    if (dist[target_id] == INF) {
        return result;
    }

    // Reconstruct shortest path from target back to start
    std::vector<int> rev_ids;
    std::vector<RouteEdge> rev_legs;
    int curr = target_id;
    while (curr != start_id) {
        rev_ids.push_back(curr);
        rev_legs.push_back(parent_edge[curr]);
        curr = parent_id[curr];
    }
    rev_ids.push_back(start_id);

    std::reverse(rev_ids.begin(), rev_ids.end());
    std::reverse(rev_legs.begin(), rev_legs.end());

    result.found = true;
    result.path_ids = std::move(rev_ids);
    for (int id : result.path_ids) {
        result.path_names.push_back(getVertexName(id));
    }
    result.legs = std::move(rev_legs);

    for (const RouteEdge& leg : result.legs) {
        result.total_distance_km += leg.distance_km;
        result.total_cost += leg.estimated_cost;
        result.total_hours += leg.travel_hours;
    }

    return result;
}
