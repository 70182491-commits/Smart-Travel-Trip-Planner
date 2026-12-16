#ifndef SMART_TRAVEL_PLANNING_SERVICE_H
#define SMART_TRAVEL_PLANNING_SERVICE_H

#include "algorithms.h"
#include "catalog_service.h"
#include "database.h"
#include "linked_list.h"
#include "models.h"
#include "queue.h"
#include "stack.h"

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

struct BudgetBreakdown {
    bool valid = false;
    std::string error;
    int destination_id = 0;
    std::string destination_name;
    int days = 1;
    int travelers = 1;
    double transportation = 0.0;
    double accommodation = 0.0;
    double food = 0.0;
    double activities = 0.0;
    double other = 0.0;
    double total = 0.0;
    double per_person = 0.0;
    double per_day = 0.0;
};

struct TripCreateInput {
    int destination_id = 0;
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
};

struct TripResult {
    bool success = false;
    int status_code = 200;
    std::string error;
    TripRecord trip;
};

struct BookingResult {
    bool success = false;
    int status_code = 200;
    std::string error;
    BookingRequest booking;
};

// Manages TripLinkedList, BookingQueue (FIFO), ActionStack (LIFO),
// budget calculation, itineraries, and admin booking reports.
class PlanningService {
public:
    PlanningService(Database& db, CatalogService& catalog);

    // Budget Calculator
    BudgetBreakdown calculateBudget(int destination_id,
                                    int days,
                                    int travelers,
                                    const std::string& accommodation_tier,
                                    const std::string& transport_mode,
                                    double other_expenses);

    // Trips (backed by MySQL + TripLinkedList + Merge Sort)
    TripResult createTrip(int user_id, const TripCreateInput& input);
    std::vector<TripRecord> getUserTrips(int user_id,
                                         const std::string& status_filter,
                                         const std::string& keyword,
                                         std::string& out_list_snapshot);
    QueryResult getTripItineraries(int trip_id);
    QueryResult getTripTravelers(int trip_id);
    bool getTripByIdForUser(int user_id, const std::string& role, int trip_id, TripRecord& out_trip);
    ExecResult deleteTrip(int user_id, const std::string& role, int trip_id);

    // Academic Booking Simulator (backed by MySQL + BookingQueue FIFO)
    bool checkDestinationAvailability(int destination_id, int travelers_count,
                                      int& out_available_slots, std::string& out_dest_name);
    BookingResult submitBooking(int user_id, int trip_id, const std::string& special_requests);
    BookingResult processNextQueuedBooking();
    BookingResult cancelBooking(int user_id, const std::string& role, int booking_id);
    BookingResult adminSetBookingStatus(int booking_id, const std::string& new_status);

    QueryResult getUserBookings(int user_id);
    QueryResult getBookingByCode(int user_id, const std::string& role, const std::string& booking_code);
    std::vector<BookingRequest> getQueueSnapshot(std::string& out_queue_text);

    // Action Stack (LIFO recent user actions)
    void recordAction(int user_id,
                      const std::string& action_type,
                      const std::string& target_label,
                      const std::string& details);
    std::vector<UserAction> getUserActions(int user_id, std::string& out_stack_text);
    bool popUserAction(int user_id, UserAction& out_action);

    // Admin Queries & Reports
    QueryResult getAllCustomers();
    QueryResult getAllBookings(const std::string& status_filter);
    QueryResult getBookingStatusSummary();
    QueryResult getTopBookedDestinations();

private:
    void syncUserTripListLocked(int user_id);
    void syncBookingQueueLocked();
    ActionStack& getOrCreateStackLocked(int user_id);
    static int computeDateDiffDays(const std::string& start_date, const std::string& end_date);
    static std::string currentTimestampStr();

    Database& db_;
    CatalogService& catalog_;
    std::mutex mutex_;
    std::unordered_map<int, std::unique_ptr<TripLinkedList>> user_trip_lists_;
    std::unordered_map<int, std::unique_ptr<ActionStack>> user_action_stacks_;
    BookingQueue booking_queue_;
};

#endif // SMART_TRAVEL_PLANNING_SERVICE_H
