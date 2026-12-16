#include "linked_list.h"
#include "algorithms.h"

#include <sstream>

TripLinkedList::~TripLinkedList() {
    clear();
}

void TripLinkedList::insertTrip(const TripRecord& trip) {
    // Update existing node if trip_id is already present in the list
    TripNode* curr = head_;
    while (curr != nullptr) {
        if (curr->data.trip_id == trip.trip_id && trip.trip_id != 0) {
            curr->data = trip;
            return;
        }
        curr = curr->next;
    }

    TripNode* node = new TripNode(trip);
    if (head_ == nullptr) {
        head_ = node;
        tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++size_;
}

bool TripLinkedList::deleteTrip(int trip_id) {
    TripNode* curr = head_;
    TripNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.trip_id == trip_id) {
            if (prev == nullptr) {
                head_ = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == tail_) {
                tail_ = prev;
            }
            delete curr;
            --size_;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool TripLinkedList::searchTrip(int trip_id, TripRecord& out_trip) const {
    TripNode* curr = head_;
    while (curr != nullptr) {
        if (curr->data.trip_id == trip_id) {
            out_trip = curr->data;
            return true;
        }
        curr = curr->next;
    }
    return false;
}

std::vector<TripRecord> TripLinkedList::searchTripsByKeyword(const std::string& keyword) const {
    std::vector<TripRecord> matches;
    std::string needle = TravelAlgorithms::toLowerCopy(keyword);

    TripNode* curr = head_;
    while (curr != nullptr) {
        if (needle.empty() ||
            TravelAlgorithms::toLowerCopy(curr->data.trip_title).find(needle) != std::string::npos ||
            TravelAlgorithms::toLowerCopy(curr->data.destination_name).find(needle) != std::string::npos ||
            TravelAlgorithms::toLowerCopy(curr->data.country).find(needle) != std::string::npos ||
            TravelAlgorithms::toLowerCopy(curr->data.trip_status).find(needle) != std::string::npos) {
            matches.push_back(curr->data);
        }
        curr = curr->next;
    }
    return matches;
}

std::string TripLinkedList::displayTrips() const {
    std::ostringstream oss;
    oss << "TripLinkedList (" << size_ << " trips):\n";
    if (head_ == nullptr) {
        oss << "  (empty)\n";
        return oss.str();
    }

    TripNode* curr = head_;
    size_t idx = 1;
    while (curr != nullptr) {
        oss << "  " << idx++ << ". [Trip #" << curr->data.trip_id << "] "
            << curr->data.trip_title << " -> " << curr->data.destination_name
            << " (" << curr->data.departure_date << " to " << curr->data.return_date
            << ", Status: " << curr->data.trip_status << ")\n";
        curr = curr->next;
    }
    return oss.str();
}

void TripLinkedList::clear() {
    TripNode* curr = head_;
    while (curr != nullptr) {
        TripNode* next_node = curr->next;
        delete curr;
        curr = next_node;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

std::vector<TripRecord> TripLinkedList::toVector() const {
    std::vector<TripRecord> items;
    items.reserve(size_);
    TripNode* curr = head_;
    while (curr != nullptr) {
        items.push_back(curr->data);
        curr = curr->next;
    }
    return items;
}
