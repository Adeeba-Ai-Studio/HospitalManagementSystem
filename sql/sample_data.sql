-- ============================================================================
-- Synthetic Sample Data for hospital_management_db
-- All patient, doctor, and user records are 100% synthetic for academic use.
-- ============================================================================

USE hospital_management_db;

-- Default Users (SHA-256 hashes of demo passwords):
--   admin       / admin123   (ADMIN)
--   dr.carter   / doctor123  (DOCTOR)
--   reception   / recept123  (RECEPTIONIST)
INSERT INTO users (username, password_hash, full_name, role, is_active) VALUES
('admin',     '240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9', 'System Administrator', 'ADMIN', 1),
('dr.carter', 'f348d5628621f3d8f59c8cabda0f8eb0aa7e0514a90be7571020b1336f26c113', 'Dr. Elena Carter',     'DOCTOR', 1),
('reception', '5545528042d61b4d32d7a713da5d0917f13af2d71cf2ffe5f8e3c6b11b78ffd0', 'Marcus Vance',         'RECEPTIONIST', 1);

-- Departments
INSERT INTO departments (name, location, head_doctor_name, phone_ext) VALUES
('Cardiology',       'Block A - Floor 2', 'Dr. Elena Carter',   'Ext-201'),
('Neurology',        'Block B - Floor 3', 'Dr. Victor Sterling','Ext-305'),
('Orthopedics',      'Block A - Floor 1', 'Dr. Priya Nair',     'Ext-108'),
('Pediatrics',       'Block C - Floor 2', 'Dr. Samuel Brooks',  'Ext-214'),
('General Medicine', 'Block D - Floor 1', 'Dr. Hannah Lin',     'Ext-102');

-- Doctors
INSERT INTO doctors (doctor_code, full_name, specialization, department_id, phone, email, consultation_fee, availability_status) VALUES
('DOC-1001', 'Dr. Elena Carter',    'Interventional Cardiology', 1, '555-0101', 'elena.carter@synthmed.org',    120.00, 'AVAILABLE'),
('DOC-1002', 'Dr. Victor Sterling', 'Clinical Neurology',        2, '555-0102', 'victor.sterling@synthmed.org', 135.00, 'AVAILABLE'),
('DOC-1003', 'Dr. Priya Nair',      'Sports Orthopedics',        3, '555-0103', 'priya.nair@synthmed.org',      110.00, 'BUSY'),
('DOC-1004', 'Dr. Samuel Brooks',   'Pediatric Care',            4, '555-0104', 'samuel.brooks@synthmed.org',    90.00, 'AVAILABLE'),
('DOC-1005', 'Dr. Hannah Lin',      'Internal Medicine',         5, '555-0105', 'hannah.lin@synthmed.org',       85.00, 'AVAILABLE'),
('DOC-1006', 'Dr. Omar Farooq',     'Electrophysiology',         1, '555-0106', 'omar.farooq@synthmed.org',     140.00, 'ON_LEAVE');

-- Synthetic Patients
INSERT INTO patients (patient_code, full_name, age, gender, blood_group, phone, email, address, emergency_contact, registration_date) VALUES
('PAT-1001', 'Liam Henderson',   34, 'Male',   'O+',  '555-1001', 'liam.henderson@example.test',   '12 Oakridge Ave',   '555-9001', '2026-10-12'),
('PAT-1002', 'Sophia Martinez',  28, 'Female', 'A+',  '555-1002', 'sophia.martinez@example.test',  '45 Maplewood Blvd', '555-9002', '2026-10-18'),
('PAT-1003', 'Noah Takahashi',   52, 'Male',   'B+',  '555-1003', 'noah.takahashi@example.test',   '89 Cedar Lane',     '555-9003', '2026-10-25'),
('PAT-1004', 'Ava Kowalski',     19, 'Female', 'AB-', '555-1004', 'ava.kowalski@example.test',     '304 Pine St',       '555-9004', '2026-11-02'),
('PAT-1005', 'Ethan Okafor',     45, 'Male',   'O-',  '555-1005', 'ethan.okafor@example.test',     '77 Birchwood Rd',   '555-9005', '2026-11-08'),
('PAT-1006', 'Maya Patel',       61, 'Female', 'A-',  '555-1006', 'maya.patel@example.test',       '19 Willow Court',   '555-9006', '2026-11-15'),
('PAT-1007', 'Lucas Fernandez',   9, 'Male',   'B-',  '555-1007', 'lucas.fernandez@example.test',  '221 Elm Street',    '555-9007', '2026-11-22'),
('PAT-1008', 'Chloe Bennett',    40, 'Female', 'O+',  '555-1008', 'chloe.bennett@example.test',    '64 Spruce Way',     '555-9008', '2026-11-28');

-- Appointments (includes WAITING queue items, SCHEDULED, COMPLETED, CANCELLED)
INSERT INTO appointments (appointment_code, patient_id, doctor_id, appointment_date, appointment_time, status, reason, queue_position) VALUES
('APT-1001', 1, 1, '2026-11-29', '09:30:00', 'COMPLETED',   'Routine blood pressure evaluation',     0),
('APT-1002', 2, 5, '2026-11-29', '10:15:00', 'COMPLETED',   'Seasonal fever and fatigue checkup',    0),
('APT-1003', 3, 2, '2026-11-30', '09:00:00', 'WAITING',     'Recurring migraine consultation',       1),
('APT-1004', 4, 3, '2026-11-30', '09:45:00', 'WAITING',     'Right ankle sprain follow-up',          2),
('APT-1005', 5, 1, '2026-11-30', '10:30:00', 'WAITING',     'Chest discomfort screening',            3),
('APT-1006', 6, 5, '2026-11-30', '11:15:00', 'SCHEDULED',   'Annual lipid profile review',           0),
('APT-1007', 7, 4, '2026-12-01', '14:00:00', 'SCHEDULED',   'Pediatric immunization booster',        0),
('APT-1008', 8, 2, '2026-11-28', '16:00:00', 'CANCELLED',   'Rescheduled by patient',                0);

-- Medical Records
INSERT INTO medical_records (patient_id, doctor_id, appointment_id, visit_date, diagnosis, prescription, notes, follow_up_date) VALUES
(1, 1, 1, '2026-11-29', 'Mild Essential Hypertension', 'Lisinopril 10mg once daily',         'Advise low-sodium diet and daily 30-min walk.', '2026-12-29'),
(2, 5, 2, '2026-11-29', 'Acute Viral Nasopharyngitis', 'Acetaminophen 500mg PRN, Hydration', 'Rest for 48 hours; return if fever > 102F.',    '2026-12-06'),
(3, 2, NULL, '2026-11-10', 'Migraine Without Aura',    'Sumatriptan 50mg at onset',          'Maintain headache trigger diary.',                '2026-12-10'),
(6, 5, NULL, '2026-11-15', 'Hyperlipidemia',           'Atorvastatin 20mg at bedtime',       'Repeat fasting lipid panel in 6 weeks.',        '2026-12-27');
