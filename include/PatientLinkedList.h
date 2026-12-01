#ifndef PATIENT_LINKED_LIST_H
#define PATIENT_LINKED_LIST_H

#include "DSA.h"
#include "Patient.h"
#include <string>

/**
 * @file PatientLinkedList.h
 * @brief Singly Linked List storing Patient records in memory.
 *
 * Demonstrates:
 *  - Self-referential node struct with pointer links
 *  - Dynamic node allocation & destructor cleanup (no memory leaks)
 *  - Linear search on linked list
 *  - Recursive node counting & recursive reverse traversal
 *  - Exporting nodes into a DynamicArray for sorting / binary search
 */
struct PatientNode {
    Patient data;
    PatientNode* next;

    explicit PatientNode(const Patient& p) : data(p), next(nullptr) {}
};

class PatientLinkedList {
private:
    PatientNode* head_;
    PatientNode* tail_;
    int count_;

    // Recursive helpers
    int countNodesRecursive(const PatientNode* node) const;
    void displayReverseRecursiveHelper(const PatientNode* node) const;
    const Patient* searchByIdRecursiveHelper(const PatientNode* node, int patientId) const;

public:
    PatientLinkedList();
    ~PatientLinkedList();

    // Disable copying to avoid accidental double-free of linked nodes
    PatientLinkedList(const PatientLinkedList&) = delete;
    PatientLinkedList& operator=(const PatientLinkedList&) = delete;

    void clear();
    void insertFront(const Patient& patient);
    void insertBack(const Patient& patient);
    bool updateById(const Patient& updated);
    bool deleteById(int patientId);

    // Searching
    Patient* searchById(int patientId);
    const Patient* searchById(int patientId) const;
    const Patient* searchByIdRecursive(int patientId) const;
    DynamicArray<Patient> searchByNameLinear(const std::string& keyword) const;

    // Traversal & Recursion demos
    int size() const;
    int countRecursive() const;
    bool empty() const;
    void displayAll() const;
    void displayReverseRecursive() const;

    // Convert to DynamicArray for Bubble Sort / Selection Sort / Binary Search
    DynamicArray<Patient> toDynamicArray() const;
    const PatientNode* getHead() const { return head_; }
};

#endif // PATIENT_LINKED_LIST_H
