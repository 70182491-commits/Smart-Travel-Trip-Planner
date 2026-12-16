#include "planning_service.h"
#include "security.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

PlanningService::PlanningService(Database& db, CatalogService& catalog)
    : db_(db), catalog_(catalog) {}

std::string PlanningService::currentTimestampStr() {
    auto now = std::chrono::system_clock::now();
    std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm_now{};
#ifdef _WIN32
    localtime_s(&tm_now, &tt);
#else
    localtime_r(&tt, &tm_now);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_now, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

int PlanningService::computeDateDiffDays(const std::string& start_date, const std::string& end_date) {
    if (!Security::isValidDateYYYYMMDD(start_date) || !Security::isValidDateYYYYMMDD(end_date)) {
        return -1;
    }
    std::tm tm_start{};
    std::tm tm_end{};
    tm_start.tm_year = std::stoi(start_date.substr(0, 4)) - 1900;
    tm_start.tm_mon  = std::stoi(start_date.substr(5, 2)) - 1;
    tm_start.tm_mday = std::stoi(start_date.substr(8, 2));
    tm_end.tm_year   = std::stoi(end_date.substr(0, 4)) - 1900;
    tm_end.tm_mon    = std::stoi(end_date.substr(5, 2)) - 1;
    tm_end.tm_mday   = std::stoi(end_date.substr(8, 2));

    std::time_t t1 = std::mktime(&tm_start);
    std::time_t t2 = std::mktime(&tm_end);
    if (t1 == -1 || t2 == -1) return -1;
    double diff_sec = std::difftime(t2, t1);
    return static_cast<int>(diff_sec / 86400.0);
}

ActionStack& PlanningService::getOrCreateStackLocked(int user_id) {
    auto it = user_action_stacks_.find(user_id);
    if (it == user_action_stacks_.end()) {
        auto ptr = std::make_unique<ActionStack>(50);
        ActionStack& ref = *ptr;
        user_action_stacks_[user_id] = std::move(ptr);
        return ref;
    }
    return *(it->second);
}

void PlanningService::syncUserTripListLocked(int user_id) {
    auto it = user_trip_lists_.find(user_id);
    if (it == user_trip_lists_.end()) {
        user_trip_lists_[user_id] = std::make_unique<TripLinkedList>();
    }
    TripLinkedList& list = *user_trip_lists_[user_id];
    list.clear();

    QueryResult q = db_.executeSelect(
        "SELECT t.trip_id, t.user_id, t.destination_id, d.name AS destination_name, d.country, "
        "       t.trip_title, t.departure_date, t.return_date, t.num_travelers, t.preferences, "
        "       t.estimated_budget, t.transport_cost, t.accommodation_cost, t.food_cost, "
        "       t.activities_cost, t.other_cost, t.trip_status "
        "FROM trips t "
        "INNER JOIN destinations d ON t.destination_id = d.destination_id "
        "WHERE t.user_id = ? "
        "ORDER BY t.departure_date ASC, t.trip_id DESC",
        { DbParam::fromInt(user_id) }
    );
    if (!q.success) return;

    for (const DbRow& r : q.rows) {
        TripRecord rec;
        rec.trip_id            = static_cast<int>(r.getInt("trip_id"));
        rec.user_id            = static_cast<int>(r.getInt("user_id"));
        rec.destination_id     = static_cast<int>(r.getInt("destination_id"));
        rec.destination_name   = r.getString("destination_name");
        rec.country            = r.getString("country");
        rec.trip_title         = r.getString("trip_title");
        rec.departure_date     = r.getString("departure_date");
        rec.return_date        = r.getString("return_date");
        rec.num_travelers      = static_cast<int>(r.getInt("num_travelers", 1));
        rec.preferences        = r.getString("preferences");
        rec.estimated_budget   = r.getDouble("estimated_budget");
        rec.transport_cost     = r.getDouble("transport_cost");
        rec.accommodation_cost = r.getDouble("accommodation_cost");
        rec.food_cost          = r.getDouble("food_cost");
        rec.activities_cost    = r.getDouble("activities_cost");
        rec.other_cost         = r.getDouble("other_cost");
        rec.trip_status        = r.getString("trip_status", "Planned");
        list.insertTrip(rec);
    }
}

void PlanningService::syncBookingQueueLocked() {
    booking_queue_.clear();

    QueryResult q = db_.executeSelect(
        "SELECT b.booking_id, b.booking_code, b.user_id, u.full_name AS customer_name, "
        "       b.trip_id, b.destination_id, d.name AS destination_name, "
        "       b.travelers_count, b.total_estimated_cost, b.booking_status, "
        "       b.special_requests, b.requested_at "
        "FROM bookings b "
        "INNER JOIN users u ON b.user_id = u.user_id "
        "INNER JOIN destinations d ON b.destination_id = d.destination_id "
        "WHERE b.booking_status = 'Pending' "
        "ORDER BY b.requested_at ASC, b.booking_id ASC"
    );
    if (!q.success) return;

    for (const DbRow& r : q.rows) {
        BookingRequest req;
        req.booking_id           = static_cast<int>(r.getInt("booking_id"));
        req.booking_code         = r.getString("booking_code");
        req.user_id              = static_cast<int>(r.getInt("user_id"));
        req.customer_name        = r.getString("customer_name");
        req.trip_id              = static_cast<int>(r.getInt("trip_id"));
        req.destination_id       = static_cast<int>(r.getInt("destination_id"));
        req.destination_name     = r.getString("destination_name");
        req.travelers_count      = static_cast<int>(r.getInt("travelers_count", 1));
        req.total_estimated_cost = r.getDouble("total_estimated_cost");
        req.booking_status       = r.getString("booking_status");
        req.special_requests     = r.getString("special_requests");
        req.requested_at         = r.getString("requested_at");
        booking_queue_.enqueue(req);
    }
}

// ----------------------------------------------------------------------------
// Budget Calculator
// ----------------------------------------------------------------------------
BudgetBreakdown PlanningService::calculateBudget(int destination_id,
                                                 int days,
                                                 int travelers,
                                                 const std::string& accommodation_tier,
                                                 const std::string& transport_mode,
                                                 double other_expenses) {
    BudgetBreakdown b;
    if (days <= 0 || days > 60) {
        b.error = "Trip duration must be between 1 and 60 days.";
        return b;
    }
    if (travelers <= 0 || travelers > 20) {
        b.error = "Number of travelers must be between 1 and 20.";
        return b;
    }
    if (other_expenses < 0.0) {
        b.error = "Other expenses cannot be negative.";
        return b;
    }

    Destination dest;
    std::string source_info;
    if (!catalog_.findDestinationById(destination_id, dest, source_info)) {
        b.error = "Selected destination was not found.";
        return b;
    }

    int base_days = dest.recommended_days > 0 ? dest.recommended_days : 5;
    double daily_base = dest.estimated_budget / static_cast<double>(base_days);

    std::string tier = TravelAlgorithms::toLowerCopy(accommodation_tier);
    double tier_mult = 1.0;
    if (tier == "budget") tier_mult = 0.72;
    else if (tier == "luxury") tier_mult = 1.55;

    std::string mode = TravelAlgorithms::toLowerCopy(transport_mode);
    double transport_mult = 1.0;
    if (mode == "train") transport_mult = 0.70;
    else if (mode == "bus") transport_mult = 0.50;

    // Proportional baseline split of destination budget
    double base_transport_pp = dest.estimated_budget * 0.30 * transport_mult;
    double base_accom_per_night = daily_base * 0.38 * tier_mult;
    double base_food_per_day = daily_base * 0.18;
    double base_act_per_day = daily_base * 0.14;

    b.destination_id   = dest.destination_id;
    b.destination_name = dest.name + ", " + dest.country;
    b.days             = days;
    b.travelers        = travelers;
    b.transportation   = std::round(base_transport_pp * travelers * 100.0) / 100.0;
    b.accommodation    = std::round(base_accom_per_night * days * travelers * 100.0) / 100.0;
    b.food             = std::round(base_food_per_day * days * travelers * 100.0) / 100.0;
    b.activities       = std::round(base_act_per_day * days * travelers * 100.0) / 100.0;
    b.other            = std::round(other_expenses * 100.0) / 100.0;
    b.total            = std::round((b.transportation + b.accommodation + b.food + b.activities + b.other) * 100.0) / 100.0;
    b.per_person       = std::round((b.total / travelers) * 100.0) / 100.0;
    b.per_day          = std::round((b.total / days) * 100.0) / 100.0;
    b.valid            = true;
    return b;
}

// ----------------------------------------------------------------------------
// Trip Planning & TripLinkedList
// ----------------------------------------------------------------------------
TripResult PlanningService::createTrip(int user_id, const TripCreateInput& input) {
    TripResult res;

    if (input.destination_id <= 0) {
        res.status_code = 400;
        res.error = "Please select a destination.";
        return res;
    }
    std::string title = Security::trim(input.trip_title);
    if (title.size() < 3 || title.size() > 150) {
        res.status_code = 400;
        res.error = "Trip title must be between 3 and 150 characters.";
        return res;
    }
    int diff_days = computeDateDiffDays(input.departure_date, input.return_date);
    if (diff_days < 0) {
        res.status_code = 400;
        res.error = "Invalid dates. Return date must be on or after departure date (YYYY-MM-DD).";
        return res;
    }
    if (input.num_travelers <= 0 || input.num_travelers > 20) {
        res.status_code = 400;
        res.error = "Number of travelers must be between 1 and 20.";
        return res;
    }

    Destination dest;
    std::string lookup_src;
    if (!catalog_.findDestinationById(input.destination_id, dest, lookup_src)) {
        res.status_code = 404;
        res.error = "Destination not found.";
        return res;
    }

    int total_days = std::max(1, diff_days + 1);
    BudgetBreakdown auto_budget = calculateBudget(dest.destination_id, total_days, input.num_travelers, "standard", "flight", 0.0);

    double t_cost = input.transport_cost > 0.0 ? input.transport_cost : auto_budget.transportation;
    double a_cost = input.accommodation_cost > 0.0 ? input.accommodation_cost : auto_budget.accommodation;
    double f_cost = input.food_cost > 0.0 ? input.food_cost : auto_budget.food;
    double act_cost = input.activities_cost > 0.0 ? input.activities_cost : auto_budget.activities;
    double o_cost = input.other_cost >= 0.0 ? input.other_cost : 0.0;
    double total_budget = input.estimated_budget > 0.0
        ? input.estimated_budget
        : (t_cost + a_cost + f_cost + act_cost + o_cost);

    if (!db_.beginTransaction()) {
        res.status_code = 500;
        res.error = "Could not start transaction: " + db_.lastError();
        return res;
    }

    ExecResult ins_trip = db_.executeModify(
        "INSERT INTO trips (user_id, destination_id, trip_title, departure_date, return_date, "
        "                   num_travelers, preferences, estimated_budget, transport_cost, "
        "                   accommodation_cost, food_cost, activities_cost, other_cost, trip_status) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, 'Planned')",
        {
            DbParam::fromInt(user_id),
            DbParam::fromInt(dest.destination_id),
            DbParam::fromString(title),
            DbParam::fromString(input.departure_date),
            DbParam::fromString(input.return_date),
            DbParam::fromInt(input.num_travelers),
            DbParam::fromString(Security::trim(input.preferences)),
            DbParam::fromDouble(total_budget),
            DbParam::fromDouble(t_cost),
            DbParam::fromDouble(a_cost),
            DbParam::fromDouble(f_cost),
            DbParam::fromDouble(act_cost),
            DbParam::fromDouble(o_cost)
        }
    );

    if (!ins_trip.success) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to save trip: " + ins_trip.error;
        return res;
    }

    int new_trip_id = static_cast<int>(ins_trip.last_insert_id);

    // Auto-generate day-by-day itinerary items (capped at 10 days for concise storage)
    int itinerary_days = std::min(total_days, 10);
    std::string pref_note = Security::trim(input.preferences);
    if (pref_note.empty()) pref_note = "Sightseeing & Local Culture";

    for (int day = 1; day <= itinerary_days; ++day) {
        std::string slot = (day == 1) ? "Afternoon" : "Morning";
        std::string act_title;
        std::string act_desc;
        double est = std::round((act_cost / itinerary_days) * 100.0) / 100.0;

        if (day == 1) {
            act_title = "Arrival in " + dest.name + " & Hotel Check-in";
            act_desc = "Settle into accommodation and enjoy an orientation walk around " + dest.name + ".";
        } else if (day == itinerary_days && itinerary_days > 1) {
            act_title = "Souvenir Market & Departure Prep";
            act_desc = "Final local cafe visit and departure transfer from " + dest.name + ".";
        } else {
            act_title = dest.name + " Highlight Tour (Day " + std::to_string(day) + ")";
            act_desc = "Curated excursion focused on: " + pref_note + ".";
        }

        ExecResult ins_it = db_.executeModify(
            "INSERT INTO itineraries (trip_id, day_number, time_slot, activity_title, activity_description, estimated_cost) "
            "VALUES (?, ?, ?, ?, ?, ?)",
            {
                DbParam::fromInt(new_trip_id),
                DbParam::fromInt(day),
                DbParam::fromString(slot),
                DbParam::fromString(act_title),
                DbParam::fromString(act_desc),
                DbParam::fromDouble(est)
            }
        );
        if (!ins_it.success) {
            db_.rollback();
            res.status_code = 500;
            res.error = "Failed to generate itinerary: " + ins_it.error;
            return res;
        }
    }

    if (!db_.commit()) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to commit trip transaction.";
        return res;
    }

    TripRecord saved{
        new_trip_id, user_id, dest.destination_id, dest.name, dest.country,
        title, input.departure_date, input.return_date, input.num_travelers,
        pref_note, total_budget, t_cost, a_cost, f_cost, act_cost, o_cost, "Planned"
    };

    {
        std::lock_guard<std::mutex> lock(mutex_);
        syncUserTripListLocked(user_id);
        getOrCreateStackLocked(user_id).push({
            user_id, "PLAN_TRIP", title,
            dest.name + " (" + input.departure_date + " to " + input.return_date + ")",
            currentTimestampStr()
        });
    }

    res.success = true;
    res.status_code = 201;
    res.trip = saved;
    return res;
}

std::vector<TripRecord> PlanningService::getUserTrips(int user_id,
                                                      const std::string& status_filter,
                                                      const std::string& keyword,
                                                      std::string& out_list_snapshot) {
    std::lock_guard<std::mutex> lock(mutex_);
    syncUserTripListLocked(user_id);
    TripLinkedList& list = *user_trip_lists_[user_id];
    out_list_snapshot = list.displayTrips();

    std::vector<TripRecord> trips = keyword.empty()
        ? list.toVector()
        : list.searchTripsByKeyword(keyword);

    std::string sf = TravelAlgorithms::toLowerCopy(status_filter);
    if (!sf.empty() && sf != "all") {
        std::vector<TripRecord> filtered;
        for (const TripRecord& t : trips) {
            if (TravelAlgorithms::toLowerCopy(t.trip_status) == sf) {
                filtered.push_back(t);
            }
        }
        trips = std::move(filtered);
    }

    TravelAlgorithms::mergeSortTrips(trips, TripSortBy::DepartureDate, true);
    return trips;
}

QueryResult PlanningService::getTripItineraries(int trip_id) {
    return db_.executeSelect(
        "SELECT itinerary_id, day_number, time_slot, activity_title, activity_description, estimated_cost "
        "FROM itineraries WHERE trip_id = ? ORDER BY day_number ASC, itinerary_id ASC",
        { DbParam::fromInt(trip_id) }
    );
}

QueryResult PlanningService::getTripTravelers(int trip_id) {
    return db_.executeSelect(
        "SELECT traveler_id, full_name, age, passport_reference, traveler_type, dietary_notes "
        "FROM travelers WHERE trip_id = ? ORDER BY traveler_id ASC",
        { DbParam::fromInt(trip_id) }
    );
}

bool PlanningService::getTripByIdForUser(int user_id, const std::string& role, int trip_id, TripRecord& out_trip) {
    std::lock_guard<std::mutex> lock(mutex_);
    syncUserTripListLocked(user_id);

    if (user_trip_lists_[user_id]->searchTrip(trip_id, out_trip)) {
        return true;
    }

    if (role == "admin") {
        QueryResult q = db_.executeSelect(
            "SELECT t.trip_id, t.user_id, t.destination_id, d.name AS destination_name, d.country, "
            "       t.trip_title, t.departure_date, t.return_date, t.num_travelers, t.preferences, "
            "       t.estimated_budget, t.transport_cost, t.accommodation_cost, t.food_cost, "
            "       t.activities_cost, t.other_cost, t.trip_status "
            "FROM trips t INNER JOIN destinations d ON t.destination_id = d.destination_id "
            "WHERE t.trip_id = ?",
            { DbParam::fromInt(trip_id) }
        );
        if (q.success && !q.rows.empty()) {
            const DbRow& r = q.rows[0];
            out_trip.trip_id = static_cast<int>(r.getInt("trip_id"));
            out_trip.user_id = static_cast<int>(r.getInt("user_id"));
            out_trip.destination_id = static_cast<int>(r.getInt("destination_id"));
            out_trip.destination_name = r.getString("destination_name");
            out_trip.country = r.getString("country");
            out_trip.trip_title = r.getString("trip_title");
            out_trip.departure_date = r.getString("departure_date");
            out_trip.return_date = r.getString("return_date");
            out_trip.num_travelers = static_cast<int>(r.getInt("num_travelers", 1));
            out_trip.preferences = r.getString("preferences");
            out_trip.estimated_budget = r.getDouble("estimated_budget");
            out_trip.transport_cost = r.getDouble("transport_cost");
            out_trip.accommodation_cost = r.getDouble("accommodation_cost");
            out_trip.food_cost = r.getDouble("food_cost");
            out_trip.activities_cost = r.getDouble("activities_cost");
            out_trip.other_cost = r.getDouble("other_cost");
            out_trip.trip_status = r.getString("trip_status");
            return true;
        }
    }
    return false;
}

ExecResult PlanningService::deleteTrip(int user_id, const std::string& role, int trip_id) {
    ExecResult res;
    TripRecord existing;
    if (!getTripByIdForUser(user_id, role, trip_id, existing)) {
        res.error = "Trip not found or access denied.";
        return res;
    }

    res = db_.executeModify(
        "DELETE FROM trips WHERE trip_id = ? AND (? = 'admin' OR user_id = ?)",
        { DbParam::fromInt(trip_id), DbParam::fromString(role), DbParam::fromInt(user_id) }
    );
    if (res.success) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (user_trip_lists_.count(existing.user_id)) {
            user_trip_lists_[existing.user_id]->deleteTrip(trip_id);
        }
        getOrCreateStackLocked(user_id).push({
            user_id, "DELETE_TRIP", existing.trip_title,
            "Removed trip #" + std::to_string(trip_id), currentTimestampStr()
        });
    }
    return res;
}

// ----------------------------------------------------------------------------
// Academic Booking Simulator & BookingQueue (FIFO)
// ----------------------------------------------------------------------------
bool PlanningService::checkDestinationAvailability(int destination_id, int travelers_count,
                                                   int& out_available_slots, std::string& out_dest_name) {
    QueryResult q = db_.executeSelect(
        "SELECT name, available_slots FROM destinations WHERE destination_id = ? AND is_active = 1",
        { DbParam::fromInt(destination_id) }
    );
    if (!q.success || q.rows.empty()) {
        out_available_slots = 0;
        return false;
    }
    out_dest_name = q.rows[0].getString("name");
    out_available_slots = static_cast<int>(q.rows[0].getInt("available_slots", 0));
    return out_available_slots >= travelers_count;
}

BookingResult PlanningService::submitBooking(int user_id, int trip_id, const std::string& special_requests) {
    BookingResult res;

    QueryResult qt = db_.executeSelect(
        "SELECT t.trip_id, t.user_id, t.destination_id, t.num_travelers, t.estimated_budget, "
        "       d.name AS destination_name, d.available_slots, u.full_name AS customer_name "
        "FROM trips t "
        "INNER JOIN destinations d ON t.destination_id = d.destination_id "
        "INNER JOIN users u ON t.user_id = u.user_id "
        "WHERE t.trip_id = ? AND t.user_id = ?",
        { DbParam::fromInt(trip_id), DbParam::fromInt(user_id) }
    );
    if (!qt.success) {
        res.status_code = 500;
        res.error = qt.error;
        return res;
    }
    if (qt.rows.empty()) {
        res.status_code = 404;
        res.error = "Trip not found for your account.";
        return res;
    }

    const DbRow& trip_row = qt.rows[0];
    int dest_id = static_cast<int>(trip_row.getInt("destination_id"));
    int travelers = static_cast<int>(trip_row.getInt("num_travelers", 1));
    int slots = static_cast<int>(trip_row.getInt("available_slots", 0));
    double total_cost = trip_row.getDouble("estimated_budget");
    std::string dest_name = trip_row.getString("destination_name");
    std::string cust_name = trip_row.getString("customer_name");

    if (slots < travelers) {
        res.status_code = 409;
        res.error = "Insufficient available academic simulation slots for " + dest_name +
                    " (available: " + std::to_string(slots) + ", requested: " + std::to_string(travelers) + ").";
        return res;
    }

    // Prevent duplicate non-cancelled booking for the same trip
    QueryResult qdup = db_.executeSelect(
        "SELECT booking_code, booking_status FROM bookings "
        "WHERE trip_id = ? AND booking_status <> 'Cancelled'",
        { DbParam::fromInt(trip_id) }
    );
    if (qdup.success && !qdup.rows.empty()) {
        res.status_code = 409;
        res.error = "This trip already has an active booking (" + qdup.rows[0].getString("booking_code") + ").";
        return res;
    }

    QueryResult qpos = db_.executeSelect(
        "SELECT COALESCE(MAX(queue_position), 0) + 1 AS next_pos FROM bookings WHERE booking_status = 'Pending'"
    );
    int queue_pos = (qpos.success && !qpos.rows.empty()) ? static_cast<int>(qpos.rows[0].getInt("next_pos", 1)) : 1;

    std::string code = "STP-2026-" + Security::generateRandomHex(3);
    for (char& ch : code) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }

    ExecResult ins = db_.executeModify(
        "INSERT INTO bookings (booking_code, user_id, trip_id, destination_id, travelers_count, "
        "                      total_estimated_cost, booking_status, queue_position, special_requests) "
        "VALUES (?, ?, ?, ?, ?, ?, 'Pending', ?, ?)",
        {
            DbParam::fromString(code),
            DbParam::fromInt(user_id),
            DbParam::fromInt(trip_id),
            DbParam::fromInt(dest_id),
            DbParam::fromInt(travelers),
            DbParam::fromDouble(total_cost),
            DbParam::fromInt(queue_pos),
            DbParam::fromString(Security::trim(special_requests))
        }
    );

    if (!ins.success) {
        res.status_code = 500;
        res.error = "Could not submit booking request: " + ins.error;
        return res;
    }

    BookingRequest req;
    req.booking_id           = static_cast<int>(ins.last_insert_id);
    req.booking_code         = code;
    req.user_id              = user_id;
    req.customer_name        = cust_name;
    req.trip_id              = trip_id;
    req.destination_id       = dest_id;
    req.destination_name     = dest_name;
    req.travelers_count      = travelers;
    req.total_estimated_cost = total_cost;
    req.booking_status       = "Pending";
    req.special_requests     = Security::trim(special_requests);
    req.requested_at         = currentTimestampStr();

    {
        std::lock_guard<std::mutex> lock(mutex_);
        syncBookingQueueLocked();
        getOrCreateStackLocked(user_id).push({
            user_id, "SUBMIT_BOOKING", code,
            dest_name + " (" + std::to_string(travelers) + " travelers)",
            currentTimestampStr()
        });
    }

    res.success = true;
    res.status_code = 201;
    res.booking = req;
    return res;
}

BookingResult PlanningService::processNextQueuedBooking() {
    BookingResult res;
    BookingRequest next_req;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        syncBookingQueueLocked();
        if (!booking_queue_.dequeue(next_req)) {
            res.status_code = 404;
            res.error = "Booking queue is empty. No pending requests to process.";
            return res;
        }
    }

    if (!db_.beginTransaction()) {
        res.status_code = 500;
        res.error = "Could not start transaction: " + db_.lastError();
        return res;
    }

    QueryResult qslot = db_.executeSelect(
        "SELECT available_slots FROM destinations WHERE destination_id = ? FOR UPDATE",
        { DbParam::fromInt(next_req.destination_id) }
    );
    if (!qslot.success || qslot.rows.empty()) {
        db_.rollback();
        res.status_code = 404;
        res.error = "Destination not found for queued booking.";
        return res;
    }

    int slots = static_cast<int>(qslot.rows[0].getInt("available_slots", 0));
    if (slots >= next_req.travelers_count) {
        ExecResult upd_dest = db_.executeModify(
            "UPDATE destinations SET available_slots = available_slots - ?, popularity = popularity + 1 "
            "WHERE destination_id = ? AND available_slots >= ?",
            {
                DbParam::fromInt(next_req.travelers_count),
                DbParam::fromInt(next_req.destination_id),
                DbParam::fromInt(next_req.travelers_count)
            }
        );
        ExecResult upd_book = db_.executeModify(
            "UPDATE bookings SET booking_status = 'Confirmed', queue_position = NULL, processed_at = NOW() "
            "WHERE booking_id = ? AND booking_status = 'Pending'",
            { DbParam::fromInt(next_req.booking_id) }
        );
        ExecResult upd_trip = db_.executeModify(
            "UPDATE trips SET trip_status = 'Upcoming' WHERE trip_id = ? AND trip_status = 'Planned'",
            { DbParam::fromInt(next_req.trip_id) }
        );

        if (!upd_dest.success || !upd_book.success || !upd_trip.success) {
            db_.rollback();
            res.status_code = 500;
            res.error = "Database error confirming booking.";
            return res;
        }
        next_req.booking_status = "Confirmed";
    } else {
        // Not enough slots remaining: mark Cancelled so FIFO queue progresses cleanly
        ExecResult upd_book = db_.executeModify(
            "UPDATE bookings SET booking_status = 'Cancelled', queue_position = NULL, "
            "                    processed_at = NOW(), cancelled_at = NOW() "
            "WHERE booking_id = ?",
            { DbParam::fromInt(next_req.booking_id) }
        );
        if (!upd_book.success) {
            db_.rollback();
            res.status_code = 500;
            res.error = "Database error cancelling unfulfilled booking.";
            return res;
        }
        next_req.booking_status = "Cancelled";
    }

    if (!db_.commit()) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to commit booking processing.";
        return res;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        syncBookingQueueLocked();
        std::string err;
        catalog_.reloadFromDb(err);
    }

    res.success = true;
    res.status_code = 200;
    res.booking = next_req;
    return res;
}

BookingResult PlanningService::cancelBooking(int user_id, const std::string& role, int booking_id) {
    BookingResult res;

    QueryResult q = db_.executeSelect(
        "SELECT b.booking_id, b.booking_code, b.user_id, b.trip_id, b.destination_id, "
        "       b.travelers_count, b.total_estimated_cost, b.booking_status, d.name AS destination_name "
        "FROM bookings b "
        "INNER JOIN destinations d ON b.destination_id = d.destination_id "
        "WHERE b.booking_id = ?",
        { DbParam::fromInt(booking_id) }
    );
    if (!q.success || q.rows.empty()) {
        res.status_code = 404;
        res.error = "Booking not found.";
        return res;
    }

    const DbRow& r = q.rows[0];
    int owner_id = static_cast<int>(r.getInt("user_id"));
    if (role != "admin" && owner_id != user_id) {
        res.status_code = 403;
        res.error = "Access denied: you can only cancel your own bookings.";
        return res;
    }

    std::string current_status = r.getString("booking_status");
    if (current_status == "Cancelled") {
        res.status_code = 400;
        res.error = "This booking is already cancelled.";
        return res;
    }

    int dest_id = static_cast<int>(r.getInt("destination_id"));
    int trip_id = static_cast<int>(r.getInt("trip_id"));
    int travelers = static_cast<int>(r.getInt("travelers_count", 1));
    std::string code = r.getString("booking_code");
    std::string dest_name = r.getString("destination_name");

    if (!db_.beginTransaction()) {
        res.status_code = 500;
        res.error = "Could not start transaction.";
        return res;
    }

    if (current_status == "Confirmed") {
        ExecResult restore = db_.executeModify(
            "UPDATE destinations SET available_slots = available_slots + ? WHERE destination_id = ?",
            { DbParam::fromInt(travelers), DbParam::fromInt(dest_id) }
        );
        if (!restore.success) {
            db_.rollback();
            res.status_code = 500;
            res.error = restore.error;
            return res;
        }
    }

    ExecResult upd_book = db_.executeModify(
        "UPDATE bookings SET booking_status = 'Cancelled', queue_position = NULL, cancelled_at = NOW() "
        "WHERE booking_id = ?",
        { DbParam::fromInt(booking_id) }
    );
    ExecResult upd_trip = db_.executeModify(
        "UPDATE trips SET trip_status = 'Cancelled' WHERE trip_id = ?",
        { DbParam::fromInt(trip_id) }
    );

    if (!upd_book.success || !upd_trip.success) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to cancel booking.";
        return res;
    }

    if (!db_.commit()) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to commit cancellation.";
        return res;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        booking_queue_.removeByBookingId(booking_id);
        syncBookingQueueLocked();
        getOrCreateStackLocked(user_id).push({
            user_id, "CANCEL_BOOKING", code,
            "Cancelled booking for " + dest_name, currentTimestampStr()
        });
        std::string err;
        catalog_.reloadFromDb(err);
    }

    res.success = true;
    res.booking.booking_id = booking_id;
    res.booking.booking_code = code;
    res.booking.booking_status = "Cancelled";
    res.booking.destination_name = dest_name;
    return res;
}

BookingResult PlanningService::adminSetBookingStatus(int booking_id, const std::string& new_status) {
    BookingResult res;
    if (new_status != "Pending" && new_status != "Confirmed" && new_status != "Cancelled") {
        res.status_code = 400;
        res.error = "Status must be Pending, Confirmed, or Cancelled.";
        return res;
    }

    QueryResult q = db_.executeSelect(
        "SELECT booking_id, booking_code, user_id, trip_id, destination_id, travelers_count, booking_status "
        "FROM bookings WHERE booking_id = ?",
        { DbParam::fromInt(booking_id) }
    );
    if (!q.success || q.rows.empty()) {
        res.status_code = 404;
        res.error = "Booking not found.";
        return res;
    }

    const DbRow& r = q.rows[0];
    std::string old_status = r.getString("booking_status");
    int dest_id = static_cast<int>(r.getInt("destination_id"));
    int trip_id = static_cast<int>(r.getInt("trip_id"));
    int travelers = static_cast<int>(r.getInt("travelers_count", 1));
    std::string code = r.getString("booking_code");

    if (old_status == new_status) {
        res.success = true;
        res.booking.booking_id = booking_id;
        res.booking.booking_code = code;
        res.booking.booking_status = new_status;
        return res;
    }

    if (!db_.beginTransaction()) {
        res.status_code = 500;
        res.error = "Could not start transaction.";
        return res;
    }

    if (old_status != "Confirmed" && new_status == "Confirmed") {
        ExecResult dec = db_.executeModify(
            "UPDATE destinations SET available_slots = available_slots - ? "
            "WHERE destination_id = ? AND available_slots >= ?",
            { DbParam::fromInt(travelers), DbParam::fromInt(dest_id), DbParam::fromInt(travelers) }
        );
        if (!dec.success || dec.affected_rows == 0) {
            db_.rollback();
            res.status_code = 409;
            res.error = "Not enough available destination slots to confirm this booking.";
            return res;
        }
    } else if (old_status == "Confirmed" && new_status != "Confirmed") {
        db_.executeModify(
            "UPDATE destinations SET available_slots = available_slots + ? WHERE destination_id = ?",
            { DbParam::fromInt(travelers), DbParam::fromInt(dest_id) }
        );
    }

    ExecResult upd;
    if (new_status == "Confirmed") {
        upd = db_.executeModify(
            "UPDATE bookings SET booking_status = 'Confirmed', queue_position = NULL, processed_at = NOW(), cancelled_at = NULL WHERE booking_id = ?",
            { DbParam::fromInt(booking_id) }
        );
        db_.executeModify("UPDATE trips SET trip_status = 'Upcoming' WHERE trip_id = ? AND trip_status IN ('Planned','Cancelled')",
                          { DbParam::fromInt(trip_id) });
    } else if (new_status == "Cancelled") {
        upd = db_.executeModify(
            "UPDATE bookings SET booking_status = 'Cancelled', queue_position = NULL, cancelled_at = NOW() WHERE booking_id = ?",
            { DbParam::fromInt(booking_id) }
        );
        db_.executeModify("UPDATE trips SET trip_status = 'Cancelled' WHERE trip_id = ?",
                          { DbParam::fromInt(trip_id) });
    } else {
        upd = db_.executeModify(
            "UPDATE bookings SET booking_status = 'Pending', queue_position = 999, processed_at = NULL, cancelled_at = NULL WHERE booking_id = ?",
            { DbParam::fromInt(booking_id) }
        );
    }

    if (!upd.success || !db_.commit()) {
        db_.rollback();
        res.status_code = 500;
        res.error = "Failed to update booking status.";
        return res;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        syncBookingQueueLocked();
        std::string err;
        catalog_.reloadFromDb(err);
    }

    res.success = true;
    res.booking.booking_id = booking_id;
    res.booking.booking_code = code;
    res.booking.booking_status = new_status;
    return res;
}

QueryResult PlanningService::getUserBookings(int user_id) {
    return db_.executeSelect(
        "SELECT b.booking_id, b.booking_code, b.trip_id, b.destination_id, "
        "       d.name AS destination_name, d.country, d.image_path, "
        "       t.trip_title, t.departure_date, t.return_date, "
        "       b.travelers_count, b.total_estimated_cost, b.booking_status, "
        "       b.queue_position, b.special_requests, b.requested_at, b.processed_at, b.cancelled_at "
        "FROM bookings b "
        "INNER JOIN trips t ON b.trip_id = t.trip_id "
        "INNER JOIN destinations d ON b.destination_id = d.destination_id "
        "WHERE b.user_id = ? "
        "ORDER BY b.requested_at DESC, b.booking_id DESC",
        { DbParam::fromInt(user_id) }
    );
}

QueryResult PlanningService::getBookingByCode(int user_id, const std::string& role, const std::string& booking_code) {
    return db_.executeSelect(
        "SELECT b.booking_id, b.booking_code, b.user_id, u.full_name AS customer_name, u.email, "
        "       b.trip_id, t.trip_title, t.departure_date, t.return_date, t.preferences, "
        "       t.transport_cost, t.accommodation_cost, t.food_cost, t.activities_cost, t.other_cost, "
        "       b.destination_id, d.name AS destination_name, d.country, d.image_path, "
        "       b.travelers_count, b.total_estimated_cost, b.booking_status, "
        "       b.queue_position, b.special_requests, b.requested_at, b.processed_at, b.cancelled_at "
        "FROM bookings b "
        "INNER JOIN users u ON b.user_id = u.user_id "
        "INNER JOIN trips t ON b.trip_id = t.trip_id "
        "INNER JOIN destinations d ON b.destination_id = d.destination_id "
        "WHERE b.booking_code = ? AND (? = 'admin' OR b.user_id = ?)",
        { DbParam::fromString(booking_code), DbParam::fromString(role), DbParam::fromInt(user_id) }
    );
}

std::vector<BookingRequest> PlanningService::getQueueSnapshot(std::string& out_queue_text) {
    std::lock_guard<std::mutex> lock(mutex_);
    syncBookingQueueLocked();
    out_queue_text = booking_queue_.displayQueue();
    return booking_queue_.toVector();
}

// ----------------------------------------------------------------------------
// ActionStack (LIFO)
// ----------------------------------------------------------------------------
void PlanningService::recordAction(int user_id,
                                   const std::string& action_type,
                                   const std::string& target_label,
                                   const std::string& details) {
    std::lock_guard<std::mutex> lock(mutex_);
    getOrCreateStackLocked(user_id).push({
        user_id, action_type, target_label, details, currentTimestampStr()
    });
}

std::vector<UserAction> PlanningService::getUserActions(int user_id, std::string& out_stack_text) {
    std::lock_guard<std::mutex> lock(mutex_);
    ActionStack& st = getOrCreateStackLocked(user_id);
    out_stack_text = st.displayHistory();
    return st.toVector();
}

bool PlanningService::popUserAction(int user_id, UserAction& out_action) {
    std::lock_guard<std::mutex> lock(mutex_);
    return getOrCreateStackLocked(user_id).pop(out_action);
}

// ----------------------------------------------------------------------------
// Admin Queries & Reports
// ----------------------------------------------------------------------------
QueryResult PlanningService::getAllCustomers() {
    return db_.executeSelect(
        "SELECT u.user_id, u.full_name, u.email, u.phone, u.city, u.country, "
        "       u.is_active, u.created_at, "
        "       COUNT(DISTINCT t.trip_id) AS trip_count, "
        "       COUNT(DISTINCT b.booking_id) AS booking_count "
        "FROM users u "
        "LEFT JOIN trips t ON u.user_id = t.user_id "
        "LEFT JOIN bookings b ON u.user_id = b.user_id "
        "WHERE u.role = 'customer' "
        "GROUP BY u.user_id, u.full_name, u.email, u.phone, u.city, u.country, u.is_active, u.created_at "
        "ORDER BY u.created_at DESC"
    );
}

QueryResult PlanningService::getAllBookings(const std::string& status_filter) {
    if (status_filter.empty() || TravelAlgorithms::toLowerCopy(status_filter) == "all") {
        return db_.executeSelect(
            "SELECT b.booking_id, b.booking_code, u.full_name AS customer_name, u.email, "
            "       d.name AS destination_name, t.trip_title, t.departure_date, t.return_date, "
            "       b.travelers_count, b.total_estimated_cost, b.booking_status, b.queue_position, "
            "       b.requested_at, b.processed_at "
            "FROM bookings b "
            "INNER JOIN users u ON b.user_id = u.user_id "
            "INNER JOIN trips t ON b.trip_id = t.trip_id "
            "INNER JOIN destinations d ON b.destination_id = d.destination_id "
            "ORDER BY b.requested_at DESC, b.booking_id DESC"
        );
    }
    return db_.executeSelect(
        "SELECT b.booking_id, b.booking_code, u.full_name AS customer_name, u.email, "
        "       d.name AS destination_name, t.trip_title, t.departure_date, t.return_date, "
        "       b.travelers_count, b.total_estimated_cost, b.booking_status, b.queue_position, "
        "       b.requested_at, b.processed_at "
        "FROM bookings b "
        "INNER JOIN users u ON b.user_id = u.user_id "
        "INNER JOIN trips t ON b.trip_id = t.trip_id "
        "INNER JOIN destinations d ON b.destination_id = d.destination_id "
        "WHERE b.booking_status = ? "
        "ORDER BY b.requested_at ASC, b.booking_id ASC",
        { DbParam::fromString(status_filter) }
    );
}

QueryResult PlanningService::getBookingStatusSummary() {
    return db_.executeSelect(
        "SELECT booking_status, COUNT(*) AS total_count, "
        "       COALESCE(SUM(total_estimated_cost), 0.00) AS total_value "
        "FROM bookings GROUP BY booking_status"
    );
}

QueryResult PlanningService::getTopBookedDestinations() {
    return db_.executeSelect(
        "SELECT d.destination_id, d.name, d.country, d.available_slots, d.popularity, "
        "       COUNT(b.booking_id) AS bookings_count, "
        "       COALESCE(SUM(b.total_estimated_cost), 0.00) AS projected_total "
        "FROM destinations d "
        "LEFT JOIN bookings b ON d.destination_id = b.destination_id AND b.booking_status <> 'Cancelled' "
        "WHERE d.is_active = 1 "
        "GROUP BY d.destination_id, d.name, d.country, d.available_slots, d.popularity "
        "ORDER BY bookings_count DESC, d.popularity DESC"
    );
}
