# Hospital Management System (C++17 + MySQL 8 + DSA) — Project Plan

## 1. Project Overview
A console-based Hospital Management System built in **C++17** (Dev-C++ / MinGW-w64 compatible) backed by **MySQL Server 8** (`hospital_management_db`) using **prepared statements** (`MYSQL_STMT`). All business logic, validation, authentication, reporting, backup handling, and Data Structures & Algorithms (DSA) are implemented natively in C++.

## 2. Core Modules
1. **Authentication & Security (`AuthService`, `Sha256`)**
   - Salted/SHA-256 password hashing in pure C++17.
   - Role-based login (`ADMIN`, `DOCTOR`, `RECEPTIONIST`) backed by the `users` table.
   - Interactive console login with masked password input (`_getch()` on Windows).
2. **Database Connectivity (`DatabaseManager`, `PreparedStatement`)**
   - RAII-managed `MYSQL*` connection and `MYSQL_STMT*` prepared statements.
   - Parameter binding (`MYSQL_BIND`) for SQL-injection-safe CRUD operations.
   - Configurable credentials via `config/db.cfg` (with interactive setup fallback).
3. **Domain Models & OOP (`Person`, `Patient`, `Doctor`, `User`, `Department`, `Appointment`, `MedicalRecord`)**
   - Inheritance hierarchy (`Patient` and `Doctor` inherit from abstract base class `Person`).
   - Encapsulation with private fields, validated setters, constructors, virtual destructors, and polymorphic `displaySummary()`.
   - Custom exception hierarchy (`HospitalException`, `DatabaseException`, `ValidationException`, `AuthenticationException`, `NotFoundException`).
4. **Native DSA Implementations**
   - **Dynamic Array (`DynamicArray<T>`)**: Template container with manual heap allocation, resizing, and Rule-of-Five memory management.
   - **Singly Linked List (`PatientLinkedList`)**: Stores in-memory patient records synced with MySQL; supports O(1) head insert, tail insert, delete by ID, linear search, and recursive count/reverse traversal.
   - **Queue (`AppointmentQueue`)**: FIFO queue managing live `WAITING` appointments; supports `enqueue`, `dequeue` (advances next patient to `IN_PROGRESS` in MySQL), and `peek`.
   - **Stack (`ActivityStack`)**: LIFO stack tracking user session operations with timestamps and undo/history inspection.
   - **Algorithms**:
     - **Linear Search** on `PatientLinkedList` and `DynamicArray`.
     - **Binary Search** (iterative & recursive) on sorted `DynamicArray<Patient>` / `DynamicArray<Doctor>` with comparison step counter.
     - **Bubble Sort** (by patient name or age, with pass/swap counters).
     - **Selection Sort** (by patient ID or doctor consultation fee, with comparison/swap counters).
     - **Recursion** (recursive node count, recursive reverse list display, recursive binary search, recursive total fee calculation).
   - **File Handling (`BackupManager`)**: CSV & SQL backup export and backup preview/restore via `<fstream>`.
5. **UI, Dashboard & Reporting (`ConsoleUI`, `HospitalApp`)**
   - Live MySQL-powered Dashboard (total patients, doctors, departments, today's appointments, waiting queue size, completed visits, medical records, estimated consultation revenue).
   - Formatted ASCII/box-drawing tables, input validation, colored status badges, and explicit confirmation prompts before deletion.
   - Reports module (department-wise doctor/appointment counts, patient blood group distribution, doctor workload, DSA benchmark/demo screen).

## 3. Directory Structure
```text
HospitalManagementSystem/
├── HospitalManagementSystem.dev   # Dev-C++ project file
├── Makefile                       # MinGW-w64 / g++ build script
├── config/
│   └── db.cfg                     # MySQL host, user, password, port, database
├── sql/
│   ├── database.sql               # Schema (6 tables, PKs, FKs, indexes)
│   └── sample_data.sql            # Synthetic sample records & default users
├── include/
│   ├── Exceptions.h
│   ├── Sha256.h
│   ├── Utils.h
│   ├── DSA.h
│   ├── Person.h
│   ├── Patient.h
│   ├── Doctor.h
│   ├── Models.h
│   ├── PatientLinkedList.h
│   ├── AppointmentQueue.h
│   ├── ActivityStack.h
│   ├── Algorithms.h
│   ├── DatabaseManager.h
│   ├── Repositories.h
│   ├── BackupManager.h
│   ├── ConsoleUI.h
│   └── HospitalApp.h
├── src/
│   ├── main.cpp
│   ├── Sha256.cpp
│   ├── Utils.cpp
│   ├── Person.cpp
│   ├── Patient.cpp
│   ├── Doctor.cpp
│   ├── PatientLinkedList.cpp
│   ├── AppointmentQueue.cpp
│   ├── ActivityStack.cpp
│   ├── DatabaseManager.cpp
│   ├── Repositories.cpp
│   ├── BackupManager.cpp
│   ├── ConsoleUI.cpp
│   └── HospitalApp.cpp
├── docs/
│   ├── PROJECT_PLAN.md
│   ├── ER_DIAGRAM.md
│   └── TEST_CASES.md
├── backups/                       # Runtime CSV/SQL backups
└── README.md                      # Complete setup, Dev-C++ config & viva guide
```
