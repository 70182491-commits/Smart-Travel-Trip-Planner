#ifndef SMART_TRAVEL_ALGORITHMS_H
#define SMART_TRAVEL_ALGORITHMS_H

#include "models.h"

#include <string>
#include <vector>

enum class DestinationSortBy {
    Name,
    Rating,
    EstimatedBudget,
    Popularity,
    Id
};

enum class TripSortBy {
    DepartureDate,
    EstimatedBudget,
    Title,
    Id
};

// Academic Searching & Sorting algorithms implemented explicitly for
// destinations and trips (Linear Search, Binary Search, Bubble Sort, Merge Sort).
namespace TravelAlgorithms {

// Case-insensitive substring helper
std::string toLowerCopy(const std::string& text);

// Searching algorithms
std::vector<Destination> linearSearchDestinations(
    const std::vector<Destination>& destinations,
    const std::string& keyword
);

// Binary Search on destinations sorted ascending by ID (returns index or -1)
int binarySearchDestinationById(
    const std::vector<Destination>& sorted_by_id,
    int destination_id
);

// Binary Search on destinations sorted ascending by lowercase name (returns index or -1)
int binarySearchDestinationByName(
    const std::vector<Destination>& sorted_by_name,
    const std::string& exact_name
);

// Linear search for a trip by ID (returns index or -1)
int linearSearchTripById(
    const std::vector<TripRecord>& trips,
    int trip_id
);

// Sorting algorithms
void bubbleSortDestinations(
    std::vector<Destination>& destinations,
    DestinationSortBy sort_by,
    bool ascending = true
);

void mergeSortDestinations(
    std::vector<Destination>& destinations,
    DestinationSortBy sort_by,
    bool ascending = true
);

void mergeSortTrips(
    std::vector<TripRecord>& trips,
    TripSortBy sort_by,
    bool ascending = true
);

} // namespace TravelAlgorithms

#endif // SMART_TRAVEL_ALGORITHMS_H
