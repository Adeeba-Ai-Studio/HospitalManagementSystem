#ifndef ACTIVITY_STACK_H
#define ACTIVITY_STACK_H

#include "DSA.h"
#include <string>

/**
 * @file ActivityStack.h
 * @brief LIFO Linked Stack for tracking user session activity history.
 *
 * Demonstrates:
 *  - Stack ADT (push, pop, peek) with O(1) operations using top_ pointer
 */
struct ActivityEntry {
    std::string timestamp;
    std::string username;
    std::string action;
    std::string details;
};

struct StackNode {
    ActivityEntry data;
    StackNode* next;

    explicit StackNode(const ActivityEntry& entry) : data(entry), next(nullptr) {}
};

class ActivityStack {
private:
    StackNode* top_;
    int count_;

public:
    ActivityStack();
    ~ActivityStack();

    ActivityStack(const ActivityStack&) = delete;
    ActivityStack& operator=(const ActivityStack&) = delete;

    void clear();
    void push(const std::string& username, const std::string& action, const std::string& details);
    bool pop(ActivityEntry& outEntry);
    bool peek(ActivityEntry& outEntry) const;

    bool empty() const;
    int size() const;
    DynamicArray<ActivityEntry> toDynamicArray() const;
};

#endif // ACTIVITY_STACK_H
