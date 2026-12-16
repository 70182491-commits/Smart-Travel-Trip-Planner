#ifndef SMART_TRAVEL_MODELS_H
#define SMART_TRAVEL_MODELS_H

#include <string>
#include <vector>

// Represents a travel destination stored in MySQL and cached in C++ structures.
struct Destination {
    int destination_id = 0;
    int category_id = 0;
    std::string category_name;
    std::string name;
    std::string country;
    std::string description;
    std::string image_path;
    double rating = 0.0;
    double estimated_budget = 0.0;
    int popularity = 0;
    int available_slots = 0;
    std::string best_season;
    int recommended_days = 5;
    bool is_active = true;
};

// Represents a weighted edge between two destinations in the Travel Graph.
struct RouteEdge {
    int route_id = 0;
    int source_id = 0;
    int target_id = 0;
    std::string source_name;
    std::string target_name;
    double distance_km = 0.0;
    double estimated_cost = 0.0;
    double travel_hours = 0.0;
    std::string transport_mode = "Flight";
};

// Result returned by Dijkstra's shortest path algorithm.
struct RouteRecommendation {
    bool found = false;
    std::string criterion = "cost";
    std::vector<int> path_ids;
    std::vector<std::string> path_names;
    std::vector<RouteEdge> legs;
    double total_distance_km = 0.0;
    double total_cost = 0.0;
    double total_hours = 0.0;
};

// Represents a user's planned trip managed in the Linked List and MySQL.
struct TripRecord {
    int trip_id = 0;
    int user_id = 0;
    int destination_id = 0;
    std::string destination_name;
    std::string country;
    std::string trip_title;
    std::string departure_date;
    std::string return_date;
    int num_travelers = 1;
    std::string preferences;
    double estimated_budget = 0.0;
    double transport_cost = 0.0;
    double accommodation_cost = 0.0;
    double food_cost = 0.0;
    double activities_cost = 0.0;
    double other_cost = 0.0;
    std::string trip_status = "Planned";
};

// Represents an academic booking request processed in FIFO order by BookingQueue.
struct BookingRequest {
    int booking_id = 0;
    std::string booking_code;
    int user_id = 0;
    std::string customer_name;
    int trip_id = 0;
    int destination_id = 0;
    std::string destination_name;
    int travelers_count = 1;
    double total_estimated_cost = 0.0;
    std::string booking_status = "Pending";
    std::string special_requests;
    std::string requested_at;
};

// Represents one user activity pushed onto the ActionStack.
struct UserAction {
    int user_id = 0;
    std::string action_type;   // e.g. "VIEW_DESTINATION", "PLAN_TRIP", "SUBMIT_BOOKING"
    std::string target_label;  // e.g. "Paris, France"
    std::string details;
    std::string timestamp;
};

#endif // SMART_TRAVEL_MODELS_H
