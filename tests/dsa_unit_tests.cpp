#include "../include/ActivityStack.h"
#include "../include/Algorithms.h"
#include "../include/AppointmentQueue.h"
#include "../include/DSA.h"
#include "../include/Doctor.h"
#include "../include/Exceptions.h"
#include "../include/Patient.h"
#include "../include/PatientLinkedList.h"
#include "../include/Sha256.h"
#include "../include/Utils.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    std::cout << "Running Hospital Management System C++17 DSA & OOP Unit Tests...\n";

    // 1. SHA-256 hash verification against sample_data.sql
    assert(Sha256::hash("admin123") == "240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9");
    assert(Sha256::hash("doctor123") == "f348d5628621f3d8f59c8cabda0f8eb0aa7e0514a90be7571020b1336f26c113");
    assert(Sha256::hash("recept123") == "5545528042d61b4d32d7a713da5d0917f13af2d71cf2ffe5f8e3c6b11b78ffd0");
    std::cout << "  [PASS] SHA-256 hashing\n";

    // 2. OOP Inheritance, Polymorphism & Validation Exceptions
    Patient p1(3, "PAT-1003", "Noah Takahashi", 52, "Male", "B+", "555-1003", "noah@example.test", "89 Cedar", "555-9003", "2026-10-25");
    Patient p2(1, "PAT-1001", "Liam Henderson", 34, "Male", "O+", "555-1001", "liam@example.test", "12 Oak", "555-9001", "2026-10-12");
    Patient p3(2, "PAT-1002", "Sophia Martinez", 28, "Female", "A+", "555-1002", "sophia@example.test", "45 Maple", "555-9002", "2026-10-18");

    Person* polyPtr = &p1;
    assert(polyPtr->getRoleType() == "Patient");

    bool caughtValidation = false;
    try {
        Patient bad(4, "PAT-1004", "Test", 200, "Male", "O+", "555-1111", "", "Addr", "555-2222", "2026-11-01");
    } catch (const ValidationException&) {
        caughtValidation = true;
    }
    assert(caughtValidation);
    std::cout << "  [PASS] OOP Polymorphism & ValidationException\n";

    // 3. Singly Linked List + Recursion
    PatientLinkedList list;
    list.insertBack(p1);
    list.insertBack(p2);
    list.insertFront(p3); // Order: p3(2), p1(3), p2(1)
    assert(list.size() == 3);
    assert(list.countRecursive() == 3);
    assert(list.searchById(3) != nullptr);
    assert(list.searchByIdRecursive(1) != nullptr);
    assert(list.searchByNameLinear("sophia").size() == 1);
    assert(list.deleteById(3) == true);
    assert(list.size() == 2);
    assert(list.countRecursive() == 2);
    list.insertBack(p1);
    std::cout << "  [PASS] PatientLinkedList & Recursion\n";

    // 4. DynamicArray, Bubble Sort, Selection Sort, Linear & Binary Search
    DynamicArray<Patient> arr = list.toDynamicArray();
    AlgorithmStats stats{};
    Algorithms::bubbleSortPatientsByAge(arr, true, &stats);
    assert(arr[0].getAge() == 28 && arr[1].getAge() == 34 && arr[2].getAge() == 52);

    Algorithms::selectionSortPatientsById(arr, &stats);
    assert(arr[0].getId() == 1 && arr[1].getId() == 2 && arr[2].getId() == 3);

    int idxIter = Algorithms::binarySearchPatientById(arr, 3, &stats);
    int idxRec  = Algorithms::binarySearchPatientByIdRecursive(arr, 2, 0, arr.size() - 1, &stats);
    assert(idxIter == 2);
    assert(idxRec == 1);
    assert(Algorithms::binarySearchPatientById(arr, 999, &stats) == -1);
    std::cout << "  [PASS] DynamicArray, Bubble Sort, Selection Sort, Binary Search (Iter & Rec)\n";

    // 5. Doctor Selection Sort & Recursive Fee Sum
    DynamicArray<Doctor> docs;
    docs.pushBack(Doctor(2, "DOC-1002", "Dr. Victor", "Neurology", 2, "Neurology", "555-0102", "v@synth.org", 135.0, "AVAILABLE"));
    docs.pushBack(Doctor(1, "DOC-1001", "Dr. Elena", "Cardiology", 1, "Cardiology", "555-0101", "e@synth.org", 120.0, "AVAILABLE"));
    Algorithms::selectionSortDoctorsByFee(docs, true);
    assert(docs[0].getId() == 1 && docs[1].getId() == 2);
    assert(std::fabs(Algorithms::sumDoctorFeesRecursive(docs, 0) - 255.0) < 0.001);
    std::cout << "  [PASS] Doctor Selection Sort & Recursive Fee Sum\n";

    // 6. Appointment FIFO Queue
    AppointmentQueue q;
    Appointment a1; a1.appointmentId = 10; a1.appointmentCode = "APT-1010";
    Appointment a2; a2.appointmentId = 11; a2.appointmentCode = "APT-1011";
    q.enqueue(a1);
    q.enqueue(a2);
    assert(q.size() == 2);
    Appointment peeked, dequeued;
    assert(q.peek(peeked) && peeked.appointmentId == 10);
    assert(q.dequeue(dequeued) && dequeued.appointmentId == 10);
    assert(q.size() == 1);
    assert(q.dequeue(dequeued) && dequeued.appointmentId == 11);
    assert(q.empty());
    std::cout << "  [PASS] AppointmentQueue (FIFO)\n";

    // 7. Activity LIFO Stack
    ActivityStack st;
    st.push("admin", "LOGIN", "Signed in");
    st.push("admin", "ADD_PATIENT", "PAT-1001");
    assert(st.size() == 2);
    ActivityEntry topEntry;
    assert(st.pop(topEntry) && topEntry.action == "ADD_PATIENT");
    assert(st.pop(topEntry) && topEntry.action == "LOGIN");
    assert(st.empty());
    std::cout << "  [PASS] ActivityStack (LIFO)\n";

    // 8. Validators
    assert(Utils::isValidDate("2026-11-30"));
    assert(!Utils::isValidDate("2026-02-30"));
    assert(Utils::isValidTime("14:30"));
    assert(!Utils::isValidTime("25:00"));
    assert(Utils::isValidBloodGroup("ab-"));
    assert(!Utils::isValidBloodGroup("Z+"));
    std::cout << "  [PASS] Date/Time/BloodGroup Validators\n";

    std::cout << "\nALL UNIT TESTS PASSED SUCCESSFULLY!\n";
    return 0;
}
