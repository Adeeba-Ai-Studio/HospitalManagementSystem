#include "PatientLinkedList.h"
#include "Utils.h"
#include <iomanip>
#include <iostream>

PatientLinkedList::PatientLinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}

PatientLinkedList::~PatientLinkedList() {
    clear();
}

void PatientLinkedList::clear() {
    PatientNode* curr = head_;
    while (curr != nullptr) {
        PatientNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    head_ = nullptr;
    tail_ = nullptr;
    count_ = 0;
}

void PatientLinkedList::insertFront(const Patient& patient) {
    PatientNode* node = new PatientNode(patient);
    node->next = head_;
    head_ = node;
    if (tail_ == nullptr) {
        tail_ = node;
    }
    ++count_;
}

void PatientLinkedList::insertBack(const Patient& patient) {
    PatientNode* node = new PatientNode(patient);
    if (tail_ == nullptr) {
        head_ = tail_ = node;
    } else {
        tail_->next = node;
        tail_ = node;
    }
    ++count_;
}

bool PatientLinkedList::updateById(const Patient& updated) {
    Patient* target = searchById(updated.getId());
    if (!target) return false;
    *target = updated;
    return true;
}

bool PatientLinkedList::deleteById(int patientId) {
    PatientNode* curr = head_;
    PatientNode* prev = nullptr;
    while (curr != nullptr) {
        if (curr->data.getId() == patientId) {
            if (prev == nullptr) {
                head_ = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == tail_) {
                tail_ = prev;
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

Patient* PatientLinkedList::searchById(int patientId) {
    PatientNode* curr = head_;
    while (curr != nullptr) {
        if (curr->data.getId() == patientId) {
            return &(curr->data);
        }
        curr = curr->next;
    }
    return nullptr;
}

const Patient* PatientLinkedList::searchById(int patientId) const {
    const PatientNode* curr = head_;
    while (curr != nullptr) {
        if (curr->data.getId() == patientId) {
            return &(curr->data);
        }
        curr = curr->next;
    }
    return nullptr;
}

const Patient* PatientLinkedList::searchByIdRecursiveHelper(const PatientNode* node, int patientId) const {
    if (node == nullptr) return nullptr;
    if (node->data.getId() == patientId) return &(node->data);
    return searchByIdRecursiveHelper(node->next, patientId);
}

const Patient* PatientLinkedList::searchByIdRecursive(int patientId) const {
    return searchByIdRecursiveHelper(head_, patientId);
}

DynamicArray<Patient> PatientLinkedList::searchByNameLinear(const std::string& keyword) const {
    DynamicArray<Patient> matches;
    const PatientNode* curr = head_;
    while (curr != nullptr) {
        if (Utils::containsIgnoreCase(curr->data.getFullName(), keyword) ||
            Utils::containsIgnoreCase(curr->data.getPatientCode(), keyword) ||
            Utils::containsIgnoreCase(curr->data.getPhone(), keyword)) {
            matches.pushBack(curr->data);
        }
        curr = curr->next;
    }
    return matches;
}

int PatientLinkedList::size() const { return count_; }
bool PatientLinkedList::empty() const { return count_ == 0; }

int PatientLinkedList::countNodesRecursive(const PatientNode* node) const {
    if (node == nullptr) return 0;
    return 1 + countNodesRecursive(node->next);
}

int PatientLinkedList::countRecursive() const {
    return countNodesRecursive(head_);
}

void PatientLinkedList::displayAll() const {
    const PatientNode* curr = head_;
    while (curr != nullptr) {
        curr->data.displaySummary();
        curr = curr->next;
    }
}

void PatientLinkedList::displayReverseRecursiveHelper(const PatientNode* node) const {
    if (node == nullptr) return;
    displayReverseRecursiveHelper(node->next);
    node->data.displaySummary();
}

void PatientLinkedList::displayReverseRecursive() const {
    if (head_ == nullptr) {
        std::cout << "  (Patient linked list is empty)\n";
        return;
    }
    displayReverseRecursiveHelper(head_);
}

DynamicArray<Patient> PatientLinkedList::toDynamicArray() const {
    DynamicArray<Patient> arr(count_);
    const PatientNode* curr = head_;
    while (curr != nullptr) {
        arr.pushBack(curr->data);
        curr = curr->next;
    }
    return arr;
}
