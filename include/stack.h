#ifndef SMART_TRAVEL_STACK_H
#define SMART_TRAVEL_STACK_H

#include "models.h"

#include <cstddef>
#include <string>
#include <vector>

// Node in the linked-list-backed LIFO Action Stack.
struct StackNode {
    UserAction data;
    StackNode* next = nullptr;

    explicit StackNode(const UserAction& action) : data(action), next(nullptr) {}
};

// Custom LIFO Stack for tracking recent user actions (navigation/planning history).
class ActionStack {
public:
    explicit ActionStack(size_t max_capacity = 50);
    ~ActionStack();

    ActionStack(const ActionStack&) = delete;
    ActionStack& operator=(const ActionStack&) = delete;

    // Core Stack operations
    void push(const UserAction& action);
    bool pop(UserAction& out_action);
    bool peek(UserAction& out_action) const;
    std::string displayHistory() const;

    void clear();
    bool isEmpty() const { return top_ == nullptr; }
    size_t size() const { return size_; }
    std::vector<UserAction> toVector() const;

private:
    StackNode* top_ = nullptr;
    size_t size_ = 0;
    size_t max_capacity_ = 50;
};

#endif // SMART_TRAVEL_STACK_H
