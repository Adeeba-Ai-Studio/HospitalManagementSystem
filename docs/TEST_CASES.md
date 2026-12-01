# Test Cases — Hospital Management System (C++17 + DSA + MySQL 8)

## A. Automated C++17 Unit Tests (`tests/dsa_unit_tests.cpp`)
Run `mingw32-make test` (or compile `tests/dsa_unit_tests.cpp` with the non-DB `.cpp` files) to verify:
1. **SHA-256 Hashing (`Sha256::hash`)**: Matches expected hex digests in `sql/sample_data.sql` (`admin123`, `doctor123`, `recept123`).
2. **OOP Inheritance & Polymorphism (`Person*` -> `Patient`)**: Virtual `getRoleType()` returns `"Patient"`, and invalid age (`200`) throws `ValidationException`.
3. **Singly Linked List (`PatientLinkedList`)**: `insertFront`, `insertBack`, `size()`, `countRecursive()`, `searchById`, `searchByIdRecursive`, `searchByNameLinear`, `deleteById`.
4. **DynamicArray & Sorting/Searching (`Algorithms`)**:
   - `bubbleSortPatientsByAge` orders ascending by age.
   - `selectionSortPatientsById` orders ascending by `patient_id`.
   - `binarySearchPatientById` (iterative & recursive) locates existing IDs and returns `-1` for missing IDs.
5. **Doctor Selection Sort & Recursion**: `selectionSortDoctorsByFee` sorts ascending by consultation fee; `sumDoctorFeesRecursive` computes exact total.
6. **FIFO Queue (`AppointmentQueue`)**: `enqueue`, `peek`, `dequeue`, `empty()`.
7. **LIFO Stack (`ActivityStack`)**: `push`, `pop`, `empty()`.
8. **Input Validators (`Utils`)**: Validates leap-year dates, 24-hour times, and ABO/Rh blood groups.

---

## B. Functional & MySQL Integration Test Cases

| ID | Module | Test Scenario | Input / Action | Expected Result |
|----|--------|---------------|----------------|-----------------|
| TC-01 | DB Connectivity | Connect with valid `config/db.cfg` | Launch app with running MySQL 8 | Connects, displays MySQL Server version, loads login screen |
| TC-02 | DB Connectivity | Invalid password / stopped server | Launch with wrong password | Catches `DatabaseException`, offers reconfigure/retry/exit without crash |
| TC-03 | Authentication | Valid login (`admin` / `admin123`) | Enter username & masked password | Grants `ADMIN` access, loads live Dashboard from MySQL, logs `LOGIN` on Stack |
| TC-04 | Authentication | Invalid password | Enter `admin` / `wrong` | Shows error, decrements attempts (max 3), exits cleanly after 3 failures |
| TC-05 | Dashboard | Live MySQL counts | Add 1 patient, return to Main Menu | `Patients` count & LinkedList count increment by 1 immediately |
| TC-06 | Patient CRUD | Add valid patient | Menu `1 -> 1`, synthetic data | Inserts via `MYSQL_STMT` prepared statement, assigns `PAT-xxxx`, appends to LinkedList |
| TC-07 | Patient Validation | Invalid age (`-5` or `150`) or blood group (`Z+`) | Enter invalid value | Caught by `ValidationException`, clear `[ERROR]` message shown, DB untouched |
| TC-08 | Patient Search | Binary Search by ID | Menu `1 -> 3 -> 2`, enter valid ID | Sorts `DynamicArray<Patient>` via Selection Sort, finds patient in `O(log n)` comparisons |
| TC-09 | Patient Sort | Bubble Sort by Age / Name | Menu `1 -> 6 -> 1` | Prints comparison & swap counts and sorted table |
| TC-10 | Patient Recursion | Recursive count & reverse display | Menu `1 -> 7` | Prints exact count via `countNodesRecursive` and reverse list via recursion |
| TC-11 | Patient Delete | Delete with confirmation | Menu `1 -> 5`, answer `n` then `y` | `n` aborts deletion; `y` deletes from MySQL (`CASCADE`) & resyncs DSA |
| TC-12 | Doctor CRUD | Add, Update, Selection Sort by Fee | Menu `2 -> 1`, `2 -> 4`, `2 -> 6` | Persists in `doctors` table, sorts by fee, computes recursive total fee |
| TC-13 | Appointment Queue | Book `WAITING` & Call Next | Menu `3 -> 1` (queue=y), `3 -> 3`, `3 -> 4` | Enqueues in FIFO `AppointmentQueue`, `dequeue()` updates status to `IN_PROGRESS` in MySQL |
| TC-14 | Appointment Cancel | Cancel appointment with confirmation | Menu `3 -> 6`, confirm `y` | Updates status to `CANCELLED` in MySQL and removes from `waitingQueue_` |
| TC-15 | Medical Records | Add & view patient medical history | Menu `4 -> 1`, then `4 -> 3` | Stores diagnosis/prescription/notes with FKs; history filters by `patient_id` |
| TC-16 | Reports & Stack | Live reports & Activity Stack | Menu `6 -> 1`, `6 -> 4` | Displays `GROUP BY` MySQL department/blood-group reports and LIFO session actions |
| TC-17 | File Backup | Export CSV & SQL + Preview | Menu `7 -> 1`, `7 -> 2`, `7 -> 3` | Creates timestamped files in `backups/` and displays preview via `std::ifstream` |
| TC-18 | SQL Restore | Restore SQL backup (ADMIN) | Menu `7 -> 4`, confirm `y` | Restores records from `.sql` file and resyncs LinkedList & Queue |
