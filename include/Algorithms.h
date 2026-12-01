#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include "DSA.h"
#include "Doctor.h"
#include "Patient.h"
#include "Utils.h"
#include <string>

/**
 * @file Algorithms.h
 * @brief Native DSA Searching, Sorting, and Recursion implementations.
 *
 * Includes metrics (comparisons & swaps) so students can clearly demonstrate
 * time complexity differences (O(n) vs O(log n), Bubble vs Selection Sort)
 * during university project evaluation.
 */
struct AlgorithmStats {
    int comparisons = 0;
    int swaps = 0;
};

namespace Algorithms {

// ----------------------------------------------------------------------------
// 1. Linear Search (O(n)) on DynamicArray
// ----------------------------------------------------------------------------
inline int linearSearchPatientById(const DynamicArray<Patient>& arr, int targetId, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    for (int i = 0; i < arr.size(); ++i) {
        if (stats) ++stats->comparisons;
        if (arr[i].getId() == targetId) return i;
    }
    return -1;
}

inline int linearSearchDoctorById(const DynamicArray<Doctor>& arr, int targetId, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    for (int i = 0; i < arr.size(); ++i) {
        if (stats) ++stats->comparisons;
        if (arr[i].getId() == targetId) return i;
    }
    return -1;
}

// ----------------------------------------------------------------------------
// 2. Bubble Sort (O(n^2))
// ----------------------------------------------------------------------------
inline void bubbleSortPatientsByAge(DynamicArray<Patient>& arr, bool ascending = true, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int n = arr.size();
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; ++j) {
            if (stats) ++stats->comparisons;
            bool shouldSwap = ascending
                ? (arr[j].getAge() > arr[j + 1].getAge())
                : (arr[j].getAge() < arr[j + 1].getAge());
            if (shouldSwap) {
                Patient temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = true;
                if (stats) ++stats->swaps;
            }
        }
        if (!swapped) break;
    }
}

inline void bubbleSortPatientsByName(DynamicArray<Patient>& arr, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int n = arr.size();
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; ++j) {
            if (stats) ++stats->comparisons;
            if (Utils::toLower(arr[j].getFullName()) > Utils::toLower(arr[j + 1].getFullName())) {
                Patient temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = true;
                if (stats) ++stats->swaps;
            }
        }
        if (!swapped) break;
    }
}

// ----------------------------------------------------------------------------
// 3. Selection Sort (O(n^2))
// ----------------------------------------------------------------------------
inline void selectionSortPatientsById(DynamicArray<Patient>& arr, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int n = arr.size();
    for (int i = 0; i < n - 1; ++i) {
        int minIdx = i;
        for (int j = i + 1; j < n; ++j) {
            if (stats) ++stats->comparisons;
            if (arr[j].getId() < arr[minIdx].getId()) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            Patient temp = arr[i];
            arr[i] = arr[minIdx];
            arr[minIdx] = temp;
            if (stats) ++stats->swaps;
        }
    }
}

inline void selectionSortDoctorsById(DynamicArray<Doctor>& arr, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int n = arr.size();
    for (int i = 0; i < n - 1; ++i) {
        int minIdx = i;
        for (int j = i + 1; j < n; ++j) {
            if (stats) ++stats->comparisons;
            if (arr[j].getId() < arr[minIdx].getId()) {
                minIdx = j;
            }
        }
        if (minIdx != i) {
            Doctor temp = arr[i];
            arr[i] = arr[minIdx];
            arr[minIdx] = temp;
            if (stats) ++stats->swaps;
        }
    }
}

inline void selectionSortDoctorsByFee(DynamicArray<Doctor>& arr, bool ascending = true, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int n = arr.size();
    for (int i = 0; i < n - 1; ++i) {
        int bestIdx = i;
        for (int j = i + 1; j < n; ++j) {
            if (stats) ++stats->comparisons;
            bool better = ascending
                ? (arr[j].getConsultationFee() < arr[bestIdx].getConsultationFee())
                : (arr[j].getConsultationFee() > arr[bestIdx].getConsultationFee());
            if (better) bestIdx = j;
        }
        if (bestIdx != i) {
            Doctor temp = arr[i];
            arr[i] = arr[bestIdx];
            arr[bestIdx] = temp;
            if (stats) ++stats->swaps;
        }
    }
}

// ----------------------------------------------------------------------------
// 4. Binary Search (O(log n)) — Iterative and Recursive on Sorted Records
// ----------------------------------------------------------------------------
inline int binarySearchPatientById(const DynamicArray<Patient>& sortedArr, int targetId, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int low = 0;
    int high = sortedArr.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (stats) ++stats->comparisons;
        int midId = sortedArr[mid].getId();
        if (midId == targetId) return mid;
        if (midId < targetId) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

inline int binarySearchPatientByIdRecursive(const DynamicArray<Patient>& sortedArr,
                                            int targetId,
                                            int low,
                                            int high,
                                            AlgorithmStats* stats = nullptr) {
    if (low > high) return -1;
    int mid = low + (high - low) / 2;
    if (stats) ++stats->comparisons;
    int midId = sortedArr[mid].getId();
    if (midId == targetId) return mid;
    if (midId < targetId) {
        return binarySearchPatientByIdRecursive(sortedArr, targetId, mid + 1, high, stats);
    }
    return binarySearchPatientByIdRecursive(sortedArr, targetId, low, mid - 1, stats);
}

inline int binarySearchPatientByName(const DynamicArray<Patient>& sortedByNameArr,
                                     const std::string& exactName,
                                     AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    std::string target = Utils::toLower(Utils::trim(exactName));
    int low = 0;
    int high = sortedByNameArr.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (stats) ++stats->comparisons;
        std::string midName = Utils::toLower(sortedByNameArr[mid].getFullName());
        if (midName == target) return mid;
        if (midName < target) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

inline int binarySearchDoctorById(const DynamicArray<Doctor>& sortedArr, int targetId, AlgorithmStats* stats = nullptr) {
    if (stats) { stats->comparisons = 0; stats->swaps = 0; }
    int low = 0;
    int high = sortedArr.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (stats) ++stats->comparisons;
        int midId = sortedArr[mid].getId();
        if (midId == targetId) return mid;
        if (midId < targetId) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

// ----------------------------------------------------------------------------
// 5. Recursive Aggregation Helper
// ----------------------------------------------------------------------------
inline double sumDoctorFeesRecursive(const DynamicArray<Doctor>& arr, int index) {
    if (index >= arr.size()) return 0.0;
    return arr[index].getConsultationFee() + sumDoctorFeesRecursive(arr, index + 1);
}

} // namespace Algorithms

#endif // ALGORITHMS_H
