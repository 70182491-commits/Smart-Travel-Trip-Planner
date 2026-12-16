#include "algorithms.h"

#include <cctype>
#include <utility>

namespace TravelAlgorithms {

std::string toLowerCopy(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (unsigned char ch : text) {
        out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
}

// ----------------------------------------------------------------------------
// Searching Algorithms
// ----------------------------------------------------------------------------
std::vector<Destination> linearSearchDestinations(
    const std::vector<Destination>& destinations,
    const std::string& keyword
) {
    std::string needle = toLowerCopy(keyword);
    if (needle.empty()) {
        return destinations;
    }

    std::vector<Destination> matches;
    for (size_t i = 0; i < destinations.size(); ++i) {
        const Destination& d = destinations[i];
        if (toLowerCopy(d.name).find(needle) != std::string::npos ||
            toLowerCopy(d.country).find(needle) != std::string::npos ||
            toLowerCopy(d.category_name).find(needle) != std::string::npos ||
            toLowerCopy(d.description).find(needle) != std::string::npos) {
            matches.push_back(d);
        }
    }
    return matches;
}

int binarySearchDestinationById(
    const std::vector<Destination>& sorted_by_id,
    int destination_id
) {
    int low = 0;
    int high = static_cast<int>(sorted_by_id.size()) - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        int mid_id = sorted_by_id[mid].destination_id;
        if (mid_id == destination_id) {
            return mid;
        }
        if (mid_id < destination_id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

int binarySearchDestinationByName(
    const std::vector<Destination>& sorted_by_name,
    const std::string& exact_name
) {
    std::string target = toLowerCopy(exact_name);
    int low = 0;
    int high = static_cast<int>(sorted_by_name.size()) - 1;

    while (low <= high) {
        int mid = low + (high - low) / 2;
        std::string mid_name = toLowerCopy(sorted_by_name[mid].name);
        if (mid_name == target) {
            return mid;
        }
        if (mid_name < target) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

int linearSearchTripById(const std::vector<TripRecord>& trips, int trip_id) {
    for (size_t i = 0; i < trips.size(); ++i) {
        if (trips[i].trip_id == trip_id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ----------------------------------------------------------------------------
// Comparator Helpers for Sorting Algorithms
// ----------------------------------------------------------------------------
namespace {

bool comesBeforeDest(const Destination& a, const Destination& b,
                     DestinationSortBy sort_by, bool ascending) {
    int cmp = 0;
    switch (sort_by) {
        case DestinationSortBy::Name: {
            std::string na = toLowerCopy(a.name);
            std::string nb = toLowerCopy(b.name);
            cmp = (na < nb) ? -1 : (na > nb ? 1 : 0);
            break;
        }
        case DestinationSortBy::Rating:
            cmp = (a.rating < b.rating) ? -1 : (a.rating > b.rating ? 1 : 0);
            break;
        case DestinationSortBy::EstimatedBudget:
            cmp = (a.estimated_budget < b.estimated_budget) ? -1
                  : (a.estimated_budget > b.estimated_budget ? 1 : 0);
            break;
        case DestinationSortBy::Popularity:
            cmp = (a.popularity < b.popularity) ? -1 : (a.popularity > b.popularity ? 1 : 0);
            break;
        case DestinationSortBy::Id:
            cmp = (a.destination_id < b.destination_id) ? -1
                  : (a.destination_id > b.destination_id ? 1 : 0);
            break;
    }
    return ascending ? (cmp <= 0) : (cmp >= 0);
}

bool comesBeforeTrip(const TripRecord& a, const TripRecord& b,
                     TripSortBy sort_by, bool ascending) {
    int cmp = 0;
    switch (sort_by) {
        case TripSortBy::DepartureDate:
            cmp = (a.departure_date < b.departure_date) ? -1
                  : (a.departure_date > b.departure_date ? 1 : 0);
            break;
        case TripSortBy::EstimatedBudget:
            cmp = (a.estimated_budget < b.estimated_budget) ? -1
                  : (a.estimated_budget > b.estimated_budget ? 1 : 0);
            break;
        case TripSortBy::Title: {
            std::string ta = toLowerCopy(a.trip_title);
            std::string tb = toLowerCopy(b.trip_title);
            cmp = (ta < tb) ? -1 : (ta > tb ? 1 : 0);
            break;
        }
        case TripSortBy::Id:
            cmp = (a.trip_id < b.trip_id) ? -1 : (a.trip_id > b.trip_id ? 1 : 0);
            break;
    }
    return ascending ? (cmp <= 0) : (cmp >= 0);
}

void mergeDestRange(std::vector<Destination>& arr, size_t left, size_t mid, size_t right,
                    DestinationSortBy sort_by, bool ascending) {
    std::vector<Destination> left_part(arr.begin() + left, arr.begin() + mid + 1);
    std::vector<Destination> right_part(arr.begin() + mid + 1, arr.begin() + right + 1);

    size_t i = 0;
    size_t j = 0;
    size_t k = left;

    while (i < left_part.size() && j < right_part.size()) {
        if (comesBeforeDest(left_part[i], right_part[j], sort_by, ascending)) {
            arr[k++] = left_part[i++];
        } else {
            arr[k++] = right_part[j++];
        }
    }
    while (i < left_part.size()) arr[k++] = left_part[i++];
    while (j < right_part.size()) arr[k++] = right_part[j++];
}

void mergeSortDestRec(std::vector<Destination>& arr, size_t left, size_t right,
                      DestinationSortBy sort_by, bool ascending) {
    if (left >= right) return;
    size_t mid = left + (right - left) / 2;
    mergeSortDestRec(arr, left, mid, sort_by, ascending);
    mergeSortDestRec(arr, mid + 1, right, sort_by, ascending);
    mergeDestRange(arr, left, mid, right, sort_by, ascending);
}

void mergeTripRange(std::vector<TripRecord>& arr, size_t left, size_t mid, size_t right,
                    TripSortBy sort_by, bool ascending) {
    std::vector<TripRecord> left_part(arr.begin() + left, arr.begin() + mid + 1);
    std::vector<TripRecord> right_part(arr.begin() + mid + 1, arr.begin() + right + 1);

    size_t i = 0;
    size_t j = 0;
    size_t k = left;

    while (i < left_part.size() && j < right_part.size()) {
        if (comesBeforeTrip(left_part[i], right_part[j], sort_by, ascending)) {
            arr[k++] = left_part[i++];
        } else {
            arr[k++] = right_part[j++];
        }
    }
    while (i < left_part.size()) arr[k++] = left_part[i++];
    while (j < right_part.size()) arr[k++] = right_part[j++];
}

void mergeSortTripRec(std::vector<TripRecord>& arr, size_t left, size_t right,
                      TripSortBy sort_by, bool ascending) {
    if (left >= right) return;
    size_t mid = left + (right - left) / 2;
    mergeSortTripRec(arr, left, mid, sort_by, ascending);
    mergeSortTripRec(arr, mid + 1, right, sort_by, ascending);
    mergeTripRange(arr, left, mid, right, sort_by, ascending);
}

} // namespace

// ----------------------------------------------------------------------------
// Sorting Algorithms
// ----------------------------------------------------------------------------
void bubbleSortDestinations(
    std::vector<Destination>& destinations,
    DestinationSortBy sort_by,
    bool ascending
) {
    const size_t n = destinations.size();
    if (n < 2) return;

    for (size_t pass = 0; pass < n - 1; ++pass) {
        bool swapped = false;
        for (size_t j = 0; j < n - 1 - pass; ++j) {
            // Swap only when strictly out of order (preserves stability)
            if (!comesBeforeDest(destinations[j], destinations[j + 1], sort_by, ascending)) {
                std::swap(destinations[j], destinations[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

void mergeSortDestinations(
    std::vector<Destination>& destinations,
    DestinationSortBy sort_by,
    bool ascending
) {
    if (destinations.size() < 2) return;
    mergeSortDestRec(destinations, 0, destinations.size() - 1, sort_by, ascending);
}

void mergeSortTrips(
    std::vector<TripRecord>& trips,
    TripSortBy sort_by,
    bool ascending
) {
    if (trips.size() < 2) return;
    mergeSortTripRec(trips, 0, trips.size() - 1, sort_by, ascending);
}

} // namespace TravelAlgorithms
