#include "queue.h"

#include <sstream>

BookingQueue::~BookingQueue() {
    clear();
}

void BookingQueue::enqueue(const BookingRequest& request) {
    QueueNode* node = new QueueNode(request);
    if (rear_ == nullptr) {
        front_ = node;
        rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    ++size_;
}

bool BookingQueue::dequeue(BookingRequest& out_request) {
    if (front_ == nullptr) {
        return false;
    }

    QueueNode* old_front = front_;
    out_request = old_front->data;
    front_ = front_->next;
    if (front_ == nullptr) {
        rear_ = nullptr;
    }
    delete old_front;
    --size_;
    return true;
}

bool BookingQueue::peek(BookingRequest& out_request) const {
    if (front_ == nullptr) {
        return false;
    }
    out_request = front_->data;
    return true;
}

bool BookingQueue::removeByBookingId(int booking_id) {
    QueueNode* curr = front_;
    QueueNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.booking_id == booking_id) {
            if (prev == nullptr) {
                front_ = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == rear_) {
                rear_ = prev;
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

std::string BookingQueue::displayQueue() const {
    std::ostringstream oss;
    oss << "BookingQueue FIFO (" << size_ << " pending requests):\n";
    if (front_ == nullptr) {
        oss << "  (queue is empty)\n";
        return oss.str();
    }

    QueueNode* curr = front_;
    size_t pos = 1;
    while (curr != nullptr) {
        oss << "  Pos #" << pos++ << ": [" << curr->data.booking_code << "] "
            << curr->data.customer_name << " -> " << curr->data.destination_name
            << " (" << curr->data.travelers_count << " travelers, $"
            << curr->data.total_estimated_cost << ", " << curr->data.booking_status << ")\n";
        curr = curr->next;
    }
    return oss.str();
}

void BookingQueue::clear() {
    QueueNode* curr = front_;
    while (curr != nullptr) {
        QueueNode* next_node = curr->next;
        delete curr;
        curr = next_node;
    }
    front_ = nullptr;
    rear_ = nullptr;
    size_ = 0;
}

std::vector<BookingRequest> BookingQueue::toVector() const {
    std::vector<BookingRequest> items;
    items.reserve(size_);
    QueueNode* curr = front_;
    while (curr != nullptr) {
        items.push_back(curr->data);
        curr = curr->next;
    }
    return items;
}
