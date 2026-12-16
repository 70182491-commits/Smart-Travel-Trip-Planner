#ifndef SMART_TRAVEL_LINKED_LIST_H
#define SMART_TRAVEL_LINKED_LIST_H

#include "models.h"

#include <cstddef>
#include <string>
#include <vector>

// Node in the singly linked list of user trips.
struct TripNode {
    TripRecord data;
    TripNode* next = nullptr;

    explicit TripNode(const TripRecord& trip) : data(trip), next(nullptr) {}
};

// Custom Singly Linked List managing a user's trip collection in memory.
class TripLinkedList {
public:
    TripLinkedList() = default;
    ~TripLinkedList();

    TripLinkedList(const TripLinkedList&) = delete;
    TripLinkedList& operator=(const TripLinkedList&) = delete;

    // Core Linked List operations
    void insertTrip(const TripRecord& trip);
    bool deleteTrip(int trip_id);
    bool searchTrip(int trip_id, TripRecord& out_trip) const;
    std::vector<TripRecord> searchTripsByKeyword(const std::string& keyword) const;
    std::string displayTrips() const;

    void clear();
    bool isEmpty() const { return head_ == nullptr; }
    size_t size() const { return size_; }
    std::vector<TripRecord> toVector() const;

private:
    TripNode* head_ = nullptr;
    TripNode* tail_ = nullptr;
    size_t size_ = 0;
};

#endif // SMART_TRAVEL_LINKED_LIST_H
