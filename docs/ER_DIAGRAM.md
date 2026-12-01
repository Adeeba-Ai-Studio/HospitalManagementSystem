# Entity-Relationship (ER) Diagram — `hospital_management_db`

## Mermaid ER Diagram

```mermaid
erDiagram
    USERS {
        int user_id PK
        varchar username UK
        varchar password_hash
        varchar full_name
        enum role "ADMIN | DOCTOR | RECEPTIONIST"
        tinyint is_active
        timestamp created_at
    }

    DEPARTMENTS {
        int department_id PK
        varchar name UK
        varchar location
        varchar head_doctor_name
        varchar phone_ext
        timestamp created_at
    }

    DOCTORS {
        int doctor_id PK
        varchar doctor_code UK
        varchar full_name
        varchar specialization
        int department_id FK
        varchar phone
        varchar email UK
        decimal consultation_fee
        enum availability_status "AVAILABLE | ON_LEAVE | BUSY"
        timestamp created_at
    }

    PATIENTS {
        int patient_id PK
        varchar patient_code UK
        varchar full_name
        int age
        enum gender "Male | Female | Other"
        varchar blood_group
        varchar phone
        varchar email
        varchar address
        varchar emergency_contact
        date registration_date
        timestamp created_at
    }

    APPOINTMENTS {
        int appointment_id PK
        varchar appointment_code UK
        int patient_id FK
        int doctor_id FK
        date appointment_date
        time appointment_time
        enum status "WAITING | SCHEDULED | IN_PROGRESS | COMPLETED | CANCELLED"
        varchar reason
        int queue_position
        timestamp created_at
    }

    MEDICAL_RECORDS {
        int record_id PK
        int patient_id FK
        int doctor_id FK
        int appointment_id FK "Nullable"
        date visit_date
        varchar diagnosis
        text prescription
        text notes
        date follow_up_date
        timestamp created_at
    }

    DEPARTMENTS ||--o{ DOCTORS : "contains (1:N)"
    PATIENTS ||--o{ APPOINTMENTS : "books (1:N)"
    DOCTORS ||--o{ APPOINTMENTS : "attends (1:N)"
    PATIENTS ||--o{ MEDICAL_RECORDS : "owns (1:N)"
    DOCTORS ||--o{ MEDICAL_RECORDS : "writes (1:N)"
    APPOINTMENTS ||--o| MEDICAL_RECORDS : "documents (0..1)"
```

## ASCII Relationship Summary

```text
+---------------+          1:N          +---------------+
|  departments  |---------------------->|    doctors    |
+---------------+                       +---------------+
| PK department_id |                    | PK doctor_id  |
| UK name          |                    | FK department_id
+---------------+                       +---------------+
                                                |       \
                                           1:N  |        \ 1:N
                                                v         v
+---------------+     1:N     +------------------+   +-------------------+
|   patients    |------------>|   appointments   |-->|  medical_records  |
+---------------+             +------------------+   +-------------------+
| PK patient_id |             | PK appointment_id|   | PK record_id      |
| UK patient_code             | FK patient_id    |   | FK patient_id     |
+---------------+             | FK doctor_id     |   | FK doctor_id      |
        \                     +------------------+   | FK appointment_id |
         \------------------------- 1:N ------------>+-------------------+

+---------------+
|     users     |  (Standalone auth & RBAC table: ADMIN / DOCTOR / RECEPTIONIST)
+---------------+
```

## Foreign Key Integrity Rules
- `doctors.department_id -> departments.department_id`: `ON DELETE RESTRICT ON UPDATE CASCADE`
- `appointments.patient_id -> patients.patient_id`: `ON DELETE CASCADE ON UPDATE CASCADE`
- `appointments.doctor_id -> doctors.doctor_id`: `ON DELETE RESTRICT ON UPDATE CASCADE`
- `medical_records.patient_id -> patients.patient_id`: `ON DELETE CASCADE ON UPDATE CASCADE`
- `medical_records.doctor_id -> doctors.doctor_id`: `ON DELETE RESTRICT ON UPDATE CASCADE`
- `medical_records.appointment_id -> appointments.appointment_id`: `ON DELETE SET NULL ON UPDATE CASCADE`
