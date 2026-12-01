#ifndef APPOINTMENT_QUEUE_H
#define APPOINTMENT_QUEUE_H

#include "DSA.h"
#include "Models.h"

/**
 * @file AppointmentQueue.h
 * @brief FIFO Linked Queue for managing hospital appointment waiting lists.
 *
 * Demonstrates:
 *  - Queue ADT (enqueue at rear, dequeue from front, peek)
 *  - O(1) enqueue and O(1) dequeue using front_ and rear_ pointers
 */
struct QueueNode {
    Appointment data;
    QueueNode* next;

    explicit QueueNode(const Appointment& appt) : data(appt), next(nullptr) {}
};

class AppointmentQueue {
private:
    QueueNode* front_;
    QueueNode* rear_;
    int count_;

public:
    AppointmentQueue();
    ~AppointmentQueue();

    AppointmentQueue(const AppointmentQueue&) = delete;
    AppointmentQueue& operator=(const AppointmentQueue&) = delete;

    void clear();
    void enqueue(const Appointment& appt);
    bool dequeue(Appointment& outAppt);
    bool peek(Appointment& outAppt) const;
    bool removeById(int appointmentId);

    bool empty() const;
    int size() const;
    DynamicArray<Appointment> toDynamicArray() const;
};

#endif // APPOINTMENT_QUEUE_H
