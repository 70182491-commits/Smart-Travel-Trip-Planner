#include "stack.h"

#include <sstream>

ActionStack::ActionStack(size_t max_capacity)
    : top_(nullptr), size_(0), max_capacity_(max_capacity > 0 ? max_capacity : 50) {}

ActionStack::~ActionStack() {
    clear();
}

void ActionStack::push(const UserAction& action) {
    StackNode* node = new StackNode(action);
    node->next = top_;
    top_ = node;
    ++size_;

    // Keep stack bounded at max_capacity_ by dropping the oldest bottom element
    if (size_ > max_capacity_) {
        StackNode* curr = top_;
        while (curr->next != nullptr && curr->next->next != nullptr) {
            curr = curr->next;
        }
        if (curr->next != nullptr) {
            delete curr->next;
            curr->next = nullptr;
            --size_;
        }
    }
}

bool ActionStack::pop(UserAction& out_action) {
    if (top_ == nullptr) {
        return false;
    }
    StackNode* old_top = top_;
    out_action = old_top->data;
    top_ = top_->next;
    delete old_top;
    --size_;
    return true;
}

bool ActionStack::peek(UserAction& out_action) const {
    if (top_ == nullptr) {
        return false;
    }
    out_action = top_->data;
    return true;
}

std::string ActionStack::displayHistory() const {
    std::ostringstream oss;
    oss << "ActionStack LIFO (" << size_ << " recent actions):\n";
    if (top_ == nullptr) {
        oss << "  (no recent actions)\n";
        return oss.str();
    }

    StackNode* curr = top_;
    size_t idx = 1;
    while (curr != nullptr) {
        oss << "  " << idx++ << ". [" << curr->data.action_type << "] "
            << curr->data.target_label;
        if (!curr->data.details.empty()) {
            oss << " - " << curr->data.details;
        }
        if (!curr->data.timestamp.empty()) {
            oss << " (" << curr->data.timestamp << ")";
        }
        oss << "\n";
        curr = curr->next;
    }
    return oss.str();
}

void ActionStack::clear() {
    StackNode* curr = top_;
    while (curr != nullptr) {
        StackNode* next_node = curr->next;
        delete curr;
        curr = next_node;
    }
    top_ = nullptr;
    size_ = 0;
}

std::vector<UserAction> ActionStack::toVector() const {
    std::vector<UserAction> items;
    items.reserve(size_);
    StackNode* curr = top_;
    while (curr != nullptr) {
        items.push_back(curr->data);
        curr = curr->next;
    }
    return items;
}
