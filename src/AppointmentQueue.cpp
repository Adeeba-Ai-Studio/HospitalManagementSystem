#include "AppointmentQueue.h"

AppointmentQueue::AppointmentQueue() : front_(nullptr), rear_(nullptr), count_(0) {}

AppointmentQueue::~AppointmentQueue() {
    clear();
}

void AppointmentQueue::clear() {
    QueueNode* curr = front_;
    while (curr != nullptr) {
        QueueNode* nxt = curr->next;
        delete curr;
        curr = nxt;
    }
    front_ = nullptr;
    rear_ = nullptr;
    count_ = 0;
}

void AppointmentQueue::enqueue(const Appointment& appt) {
    QueueNode* node = new QueueNode(appt);
    if (rear_ == nullptr) {
        front_ = rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    ++count_;
}

bool AppointmentQueue::dequeue(Appointment& outAppt) {
    if (front_ == nullptr) return false;
    QueueNode* temp = front_;
    outAppt = temp->data;
    front_ = front_->next;
    if (front_ == nullptr) {
        rear_ = nullptr;
    }
    delete temp;
    --count_;
    return true;
}

bool AppointmentQueue::peek(Appointment& outAppt) const {
    if (front_ == nullptr) return false;
    outAppt = front_->data;
    return true;
}

bool AppointmentQueue::removeById(int appointmentId) {
    QueueNode* curr = front_;
    QueueNode* prev = nullptr;
    while (curr != nullptr) {
        if (curr->data.appointmentId == appointmentId) {
            if (prev == nullptr) {
                front_ = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == rear_) {
                rear_ = prev;
            }
            delete curr;
            --count_;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool AppointmentQueue::empty() const { return count_ == 0; }
int AppointmentQueue::size() const { return count_; }

DynamicArray<Appointment> AppointmentQueue::toDynamicArray() const {
    DynamicArray<Appointment> arr(count_);
    QueueNode* curr = front_;
    while (curr != nullptr) {
        arr.pushBack(curr->data);
        curr = curr->next;
    }
    return arr;
}
