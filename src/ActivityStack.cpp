#include "ActivityStack.h"
#include "Utils.h"

ActivityStack::ActivityStack() : top_(nullptr), count_(0) {}

ActivityStack::~ActivityStack() {
    clear();
}

void ActivityStack::clear() {
    StackNode* curr = top_;
    while (curr != nullptr) {
        StackNode* nxt = curr->next;
        delete curr;
        curr = nxt;
    }
    top_ = nullptr;
    count_ = 0;
}

void ActivityStack::push(const std::string& username, const std::string& action, const std::string& details) {
    ActivityEntry entry;
    entry.timestamp = Utils::currentTimestamp();
    entry.username = username;
    entry.action = action;
    entry.details = details;

    StackNode* node = new StackNode(entry);
    node->next = top_;
    top_ = node;
    ++count_;
}

bool ActivityStack::pop(ActivityEntry& outEntry) {
    if (top_ == nullptr) return false;
    StackNode* temp = top_;
    outEntry = temp->data;
    top_ = top_->next;
    delete temp;
    --count_;
    return true;
}

bool ActivityStack::peek(ActivityEntry& outEntry) const {
    if (top_ == nullptr) return false;
    outEntry = top_->data;
    return true;
}

bool ActivityStack::empty() const { return count_ == 0; }
int ActivityStack::size() const { return count_; }

DynamicArray<ActivityEntry> ActivityStack::toDynamicArray() const {
    DynamicArray<ActivityEntry> arr(count_);
    StackNode* curr = top_;
    while (curr != nullptr) {
        arr.pushBack(curr->data);
        curr = curr->next;
    }
    return arr;
}
