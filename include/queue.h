#ifndef SMART_TRAVEL_QUEUE_H
#define SMART_TRAVEL_QUEUE_H

#include "models.h"

#include <cstddef>
#include <string>
#include <vector>

// Node in the linked-list-backed FIFO Booking Request Queue.
struct QueueNode {
    BookingRequest data;
    QueueNode* next = nullptr;

    explicit QueueNode(const BookingRequest& req) : data(req), next(nullptr) {}
};

// Custom FIFO Queue for processing academic booking requests in arrival order.
class BookingQueue {
public:
    BookingQueue() = default;
    ~BookingQueue();

    BookingQueue(const BookingQueue&) = delete;
    BookingQueue& operator=(const BookingQueue&) = delete;

    // Core Queue operations
    void enqueue(const BookingRequest& request);
    bool dequeue(BookingRequest& out_request);
    bool peek(BookingRequest& out_request) const;
    bool removeByBookingId(int booking_id);
    std::string displayQueue() const;

    void clear();
    bool isEmpty() const { return front_ == nullptr; }
    size_t size() const { return size_; }
    std::vector<BookingRequest> toVector() const;

private:
    QueueNode* front_ = nullptr;
    QueueNode* rear_ = nullptr;
    size_t size_ = 0;
};

#endif // SMART_TRAVEL_QUEUE_H
