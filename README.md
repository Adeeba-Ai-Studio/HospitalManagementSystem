# Hospital Management System (C++17 + DSA + MySQL Server 8)

A complete, modular **C++17 console Hospital Management System** built for university **Data Structures & Algorithms (DSA)** and **Database Management** coursework, compatible with **Dev-C++ (64-bit MinGW GCC)** and **MySQL Server 8**.

> **Note on Sample Data**: All patient, doctor, and staff records in `sql/sample_data.sql` are 100% synthetic.

---

## Key Features

### 1. Core Modules
- **Authentication & Role-Based Login**: Masked password entry (`_getch()`), pure-C++ SHA-256 hashing (`Sha256`), and roles (`ADMIN`, `DOCTOR`, `RECEPTIONIST`) backed by the `users` table.
- **Live MySQL Dashboard**: Real-time statistics queried directly from `hospital_management_db` (total patients, doctors, available doctors, departments, appointments, waiting queue count, today's visits, medical records, and completed consultation revenue).
- **Patient Management**: Add, view, search, update, and delete (with confirmation), synced with an in-memory **Singly Linked List**.
- **Doctor Management**: Full CRUD linked to `departments`, availability status (`AVAILABLE`, `BUSY`, `ON_LEAVE`), Selection Sort by fee, and recursive total fee sum.
- **Appointments & FIFO Waiting Queue**: Book appointments (`WAITING` or `SCHEDULED`), inspect the live **FIFO Queue**, call the next patient (`dequeue` updates status to `IN_PROGRESS` in MySQL), update/complete, or cancel with confirmation.
- **Medical Records**: Add, view all, filter by patient history, update, and delete diagnoses, prescriptions, notes, and follow-up dates.
- **Departments & Staff Users**: View/add departments and manage staff accounts (`ADMIN` role).
- **Reports & DSA Live Explorer**: Live MySQL `GROUP BY` reports (department workload & blood group distribution), Linear vs Binary Search benchmarks, Bubble vs Selection Sort benchmarks, and LIFO Activity Stack viewer.
- **File Handling Backups**: Export full CSV and SQL backups to `backups/`, list/preview backup files, and restore `.sql` backups (`ADMIN`).

### 2. OOP & C++17 Concepts Demonstrated
- **Inheritance & Polymorphism**: Abstract base class `Person` (`include/Person.h`) with pure virtual `getRoleType()` and `displaySummary()`, overridden by `Patient` and `Doctor`.
- **Encapsulation**: Private attributes with validated setters throwing custom exceptions.
- **Constructors, Virtual Destructors & RAII**: `DatabaseManager` (`MYSQL*`) and `PreparedStatement` (`MYSQL_STMT*`) safely allocate and release database handles in constructors/destructors; `DynamicArray<T>` implements the Rule of Five.
- **Exception Handling**: Custom hierarchy (`HospitalException`, `DatabaseException`, `ValidationException`, `AuthenticationException`, `NotFoundException`).

### 3. Native C++ DSA Implementations
| Structure / Algorithm | File | Usage in Project |
|---|---|---|
| **Dynamic Array (`DynamicArray<T>`)** | `include/DSA.h` | Custom heap-allocated array with Rule-of-Five for doctors, appointments, sorting & binary search |
| **Singly Linked List (`PatientLinkedList`)** | `include/PatientLinkedList.h` | In-memory patient records (`insertFront`, `insertBack`, `deleteById`, linear search) |
| **Queue (`AppointmentQueue`)** | `include/AppointmentQueue.h` | FIFO waiting list (`enqueue`, `dequeue`, `peek`) for `WAITING` appointments |
| **Stack (`ActivityStack`)** | `include/ActivityStack.h` | LIFO session activity log (`push`, `pop`, `peek`) |
| **Linear Search** | `include/Algorithms.h`, `PatientLinkedList.cpp` | Unsorted traversal search by ID, name, phone, or code |
| **Binary Search (Iterative & Recursive)** | `include/Algorithms.h` | $O(\log n)$ search on Selection-Sorted `DynamicArray<Patient>` / `Doctor` with comparison count |
| **Bubble Sort** | `include/Algorithms.h` | Sort patients by age or name with comparison/swap counters |
| **Selection Sort** | `include/Algorithms.h` | Sort patients by ID (before Binary Search) and doctors by consultation fee |
| **Recursion** | `PatientLinkedList.cpp`, `Algorithms.h` | Recursive node count, recursive reverse list display, recursive binary search, recursive fee sum |
| **File Handling (`<fstream>`)** | `include/BackupManager.h` | Timestamped CSV & SQL backup export, preview, and SQL restore |

---

## Important Note: Dev-C++ Compatibility & MySQL Connector/C++ vs `libmysql`

Students often hit linker crashes when trying to link Oracle's prebuilt **MySQL Connector/C++ (`mysqlcppconn8`)** DLLs inside **Dev-C++ (MinGW GCC)** because Oracle's Windows Connector/C++ binaries are compiled with **Microsoft Visual Studio (MSVC)**—their C++ ABI (`std::string`, name mangling, exceptions) is incompatible with MinGW GCC.

To guarantee **100% Dev-C++ (MinGW GCC) compatibility** while using **MySQL Server 8** and **real Prepared Statements**:
- This project uses the **MySQL 8 C Client API (`mysql.h` + `libmysql.dll`)**—included with MySQL Server 8 and MySQL Connector/C—wrapped inside clean C++17 OOP classes (`DatabaseManager` and `PreparedStatement` using `MYSQL_STMT` and `MYSQL_BIND`).
- Because `libmysql` exposes a C ABI (`extern "C"`), it links cleanly with **64-bit Dev-C++ (TDM-GCC / MinGW-w64)** and **g++ -std=c++17**.

---

## Complete Installation & Setup Guide (Windows + Dev-C++)

### Step 1: Install MySQL Server 8
1. Download **MySQL Installer for Windows** (or MySQL Server 8.0/8.4) from <https://dev.mysql.com/downloads/installer/>.
2. Choose **Developer Default** or **Custom** and install **MySQL Server 8.x (64-bit)** and **MySQL Workbench** (optional).
3. During configuration:
   - Keep port `3306`.
   - Set a `root` password (remember it for `config/db.cfg`).
   - Start the `MySQL80` Windows service.
4. *(Optional)* Also install **MySQL Connector/C++** from <https://dev.mysql.com/downloads/connector/cpp/> if required by your course rubric (note: for Dev-C++ MinGW compilation, link against `libmysql` in `C:\Program Files\MySQL\MySQL Server 8.0\lib`).

### Step 2: Create the Database and Sample Data
Open **MySQL Command Line Client** or **MySQL Workbench** and execute:
```sql
SOURCE C:/path/to/HospitalManagementSystem/sql/database.sql;
SOURCE C:/path/to/HospitalManagementSystem/sql/sample_data.sql;
```
Or from PowerShell / Command Prompt:
```cmd
mysql -u root -p < sql\database.sql
mysql -u root -p < sql\sample_data.sql
```

### Step 3: Configure `config/db.cfg`
Edit `config/db.cfg`:
```ini
host=127.0.0.1
port=3306
user=root
password=YOUR_MYSQL_ROOT_PASSWORD
database=hospital_management_db
```

### Step 4: Configure Dev-C++ (64-bit)
> **Important**: Make sure Dev-C++ is using a **64-bit compiler** (e.g., `TDM-GCC 64-bit` or `MinGW-w64 x86_64`) matching your 64-bit MySQL Server 8 installation.

1. Open `HospitalManagementSystem.dev` in **Embarcadero Dev-C++ 6.3** (or Orwell Dev-C++).
2. Go to **Project -> Project Options -> Parameters**:
   - Under **C++ Compiler**, verify: `-std=c++17`
   - Under **Linker**, verify: `-lmysql`
3. Go to **Project -> Project Options -> Directories**:
   - **Include Directories**:
     - `include`
     - `C:\Program Files\MySQL\MySQL Server 8.0\include` *(adjust if your MySQL version is 8.4)*
   - **Library Directories**:
     - `C:\Program Files\MySQL\MySQL Server 8.0\lib`
4. **MinGW Import Library Fix (if Dev-C++ gives `cannot find -lmysql` or `undefined reference to mysql_init`)**:
   Open Command Prompt inside `C:\Program Files\MySQL\MySQL Server 8.0\lib` (or copy `libmysql.dll` to your project folder first) and generate a MinGW `.a` import library:
   ```cmd
   gendef libmysql.dll
   dlltool -d libmysql.def -l libmysql.a -D libmysql.dll
   ```
   Place `libmysql.a` in your library directory and copy `libmysql.dll` (and, if MySQL's `bin` folder is not on your system `PATH`, `libssl-3-x64.dll` and `libcrypto-3-x64.dll` from `C:\Program Files\MySQL\MySQL Server 8.x\bin`) into the same folder as `HospitalManagementSystem.exe`.
5. Press **F11 (Compile & Run)** in Dev-C++!

### Step 5: Alternative Command-Line Build (`Makefile`)
If using MinGW-w64 `g++` + `mingw32-make`:
```cmd
mingw32-make MYSQL_INC="C:/Program Files/MySQL/MySQL Server 8.0/include" MYSQL_LIB="C:/Program Files/MySQL/MySQL Server 8.0/lib"
copy "C:\Program Files\MySQL\MySQL Server 8.0\lib\libmysql.dll" .
HospitalManagementSystem.exe
```
Run standalone DSA/OOP unit tests (no MySQL needed):
```cmd
mingw32-make test
```

---

## Default Login Credentials (Synthetic Demo Accounts)

| Username | Password | Role | Capabilities |
|---|---|---|---|
| `admin` | `admin123` | `ADMIN` | Full access (CRUD, departments, user creation, SQL restore, backups) |
| `dr.carter` | `doctor123` | `DOCTOR` | Patient/Doctor/Appointment/Medical Record management, reports |
| `reception` | `recept123` | `RECEPTIONIST` | Registration, appointments, FIFO waiting queue, searches |

---

## Documentation
- [Project Plan](docs/PROJECT_PLAN.md)
- [ER Diagram](docs/ER_DIAGRAM.md)
- [Test Cases](docs/TEST_CASES.md)

---

## Hosting on GitHub (Quick Commands)
```bash
git init
git add .
git commit -m "Initial commit: Hospital Management System (C++17, DSA, MySQL 8)"
git branch -M main
git remote add origin https://github.com/<YOUR_USERNAME>/HospitalManagementSystem.git
git push -u origin main
```
