/**
 * Storage & Seed Data Layer
 * Mirrors hospital_management_db (MySQL 8) schema and sql/sample_data.sql
 * with localStorage persistence + CSV / SQL / JSON backup generation.
 */

const STORAGE_KEY = "hms_hospital_management_db_v1";

export function createSeedDatabase() {
  const today = new Date().toISOString().slice(0, 10);
  return {
    users: [
      {
        user_id: 1,
        username: "admin",
        password_hash: "240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9",
        full_name: "System Administrator",
        role: "ADMIN",
        is_active: true
      },
      {
        user_id: 2,
        username: "dr.carter",
        password_hash: "f348d5628621f3d8f59c8cabda0f8eb0aa7e0514a90be7571020b1336f26c113",
        full_name: "Dr. Elena Carter",
        role: "DOCTOR",
        doctor_id: 1,
        is_active: true
      },
      {
        user_id: 3,
        username: "reception",
        password_hash: "5545528042d61b4d32d7a713da5d0917f13af2d71cf2ffe5f8e3c6b11b78ffd0",
        full_name: "Marcus Vance",
        role: "RECEPTIONIST",
        is_active: true
      }
    ],
    departments: [
      { department_id: 1, name: "Cardiology", location: "Block A - Floor 2", head_doctor_name: "Dr. Elena Carter", phone_ext: "Ext-201" },
      { department_id: 2, name: "Neurology", location: "Block B - Floor 3", head_doctor_name: "Dr. Victor Sterling", phone_ext: "Ext-305" },
      { department_id: 3, name: "Orthopedics", location: "Block A - Floor 1", head_doctor_name: "Dr. Priya Nair", phone_ext: "Ext-108" },
      { department_id: 4, name: "Pediatrics", location: "Block C - Floor 2", head_doctor_name: "Dr. Samuel Brooks", phone_ext: "Ext-214" },
      { department_id: 5, name: "General Medicine", location: "Block D - Floor 1", head_doctor_name: "Dr. Hannah Lin", phone_ext: "Ext-102" }
    ],
    doctors: [
      { doctor_id: 1, doctor_code: "DOC-1001", full_name: "Dr. Elena Carter", specialization: "Interventional Cardiology", department_id: 1, phone: "555-0101", email: "elena.carter@synthmed.org", consultation_fee: 120.0, availability_status: "AVAILABLE" },
      { doctor_id: 2, doctor_code: "DOC-1002", full_name: "Dr. Victor Sterling", specialization: "Clinical Neurology", department_id: 2, phone: "555-0102", email: "victor.sterling@synthmed.org", consultation_fee: 135.0, availability_status: "AVAILABLE" },
      { doctor_id: 3, doctor_code: "DOC-1003", full_name: "Dr. Priya Nair", specialization: "Sports Orthopedics", department_id: 3, phone: "555-0103", email: "priya.nair@synthmed.org", consultation_fee: 110.0, availability_status: "BUSY" },
      { doctor_id: 4, doctor_code: "DOC-1004", full_name: "Dr. Samuel Brooks", specialization: "Pediatric Care", department_id: 4, phone: "555-0104", email: "samuel.brooks@synthmed.org", consultation_fee: 90.0, availability_status: "AVAILABLE" },
      { doctor_id: 5, doctor_code: "DOC-1005", full_name: "Dr. Hannah Lin", specialization: "Internal Medicine", department_id: 5, phone: "555-0105", email: "hannah.lin@synthmed.org", consultation_fee: 85.0, availability_status: "AVAILABLE" },
      { doctor_id: 6, doctor_code: "DOC-1006", full_name: "Dr. Omar Farooq", specialization: "Electrophysiology", department_id: 1, phone: "555-0106", email: "omar.farooq@synthmed.org", consultation_fee: 140.0, availability_status: "ON_LEAVE" }
    ],
    patients: [
      { patient_id: 1, patient_code: "PAT-1001", full_name: "Liam Henderson", age: 34, gender: "Male", blood_group: "O+", phone: "555-1001", email: "liam.henderson@example.test", address: "12 Oakridge Ave", emergency_contact: "555-9001", registration_date: "2026-10-12" },
      { patient_id: 2, patient_code: "PAT-1002", full_name: "Sophia Martinez", age: 28, gender: "Female", blood_group: "A+", phone: "555-1002", email: "sophia.martinez@example.test", address: "45 Maplewood Blvd", emergency_contact: "555-9002", registration_date: "2026-10-18" },
      { patient_id: 3, patient_code: "PAT-1003", full_name: "Noah Takahashi", age: 52, gender: "Male", blood_group: "B+", phone: "555-1003", email: "noah.takahashi@example.test", address: "89 Cedar Lane", emergency_contact: "555-9003", registration_date: "2026-10-25" },
      { patient_id: 4, patient_code: "PAT-1004", full_name: "Ava Kowalski", age: 19, gender: "Female", blood_group: "AB-", phone: "555-1004", email: "ava.kowalski@example.test", address: "304 Pine St", emergency_contact: "555-9004", registration_date: "2026-11-02" },
      { patient_id: 5, patient_code: "PAT-1005", full_name: "Ethan Okafor", age: 45, gender: "Male", blood_group: "O-", phone: "555-1005", email: "ethan.okafor@example.test", address: "77 Birchwood Rd", emergency_contact: "555-9005", registration_date: "2026-11-08" },
      { patient_id: 6, patient_code: "PAT-1006", full_name: "Maya Patel", age: 61, gender: "Female", blood_group: "A-", phone: "555-1006", email: "maya.patel@example.test", address: "19 Willow Court", emergency_contact: "555-9006", registration_date: "2026-11-15" },
      { patient_id: 7, patient_code: "PAT-1007", full_name: "Lucas Fernandez", age: 9, gender: "Male", blood_group: "B-", phone: "555-1007", email: "lucas.fernandez@example.test", address: "221 Elm Street", emergency_contact: "555-9007", registration_date: "2026-11-22" },
      { patient_id: 8, patient_code: "PAT-1008", full_name: "Chloe Bennett", age: 40, gender: "Female", blood_group: "O+", phone: "555-1008", email: "chloe.bennett@example.test", address: "64 Spruce Way", emergency_contact: "555-9008", registration_date: "2026-11-28" }
    ],
    appointments: [
      { appointment_id: 1, appointment_code: "APT-1001", patient_id: 1, doctor_id: 1, appointment_date: "2026-11-29", appointment_time: "09:30", status: "COMPLETED", reason: "Routine blood pressure evaluation", queue_position: 0 },
      { appointment_id: 2, appointment_code: "APT-1002", patient_id: 2, doctor_id: 5, appointment_date: "2026-11-29", appointment_time: "10:15", status: "COMPLETED", reason: "Seasonal fever and fatigue checkup", queue_position: 0 },
      { appointment_id: 3, appointment_code: "APT-1003", patient_id: 3, doctor_id: 2, appointment_date: today, appointment_time: "09:00", status: "WAITING", reason: "Recurring migraine consultation", queue_position: 1 },
      { appointment_id: 4, appointment_code: "APT-1004", patient_id: 4, doctor_id: 3, appointment_date: today, appointment_time: "09:45", status: "WAITING", reason: "Right ankle sprain follow-up", queue_position: 2 },
      { appointment_id: 5, appointment_code: "APT-1005", patient_id: 5, doctor_id: 1, appointment_date: today, appointment_time: "10:30", status: "WAITING", reason: "Chest discomfort screening", queue_position: 3 },
      { appointment_id: 6, appointment_code: "APT-1006", patient_id: 6, doctor_id: 5, appointment_date: today, appointment_time: "11:15", status: "SCHEDULED", reason: "Annual lipid profile review", queue_position: 0 },
      { appointment_id: 7, appointment_code: "APT-1007", patient_id: 7, doctor_id: 4, appointment_date: "2026-12-01", appointment_time: "14:00", status: "SCHEDULED", reason: "Pediatric immunization booster", queue_position: 0 },
      { appointment_id: 8, appointment_code: "APT-1008", patient_id: 8, doctor_id: 2, appointment_date: "2026-11-28", appointment_time: "16:00", status: "CANCELLED", reason: "Rescheduled by patient", queue_position: 0 }
    ],
    medical_records: [
      { record_id: 1, patient_id: 1, doctor_id: 1, appointment_id: 1, visit_date: "2026-11-29", diagnosis: "Mild Essential Hypertension", prescription: "Lisinopril 10mg once daily", notes: "Advise low-sodium diet and daily 30-min walk.", follow_up_date: "2026-12-29" },
      { record_id: 2, patient_id: 2, doctor_id: 5, appointment_id: 2, visit_date: "2026-11-29", diagnosis: "Acute Viral Nasopharyngitis", prescription: "Acetaminophen 500mg PRN, Hydration", notes: "Rest for 48 hours; return if fever > 102F.", follow_up_date: "2026-12-06" },
      { record_id: 3, patient_id: 3, doctor_id: 2, appointment_id: null, visit_date: "2026-11-10", diagnosis: "Migraine Without Aura", prescription: "Sumatriptan 50mg at onset", notes: "Maintain headache trigger diary.", follow_up_date: "2026-12-10" },
      { record_id: 4, patient_id: 6, doctor_id: 5, appointment_id: null, visit_date: "2026-11-15", diagnosis: "Hyperlipidemia", prescription: "Atorvastatin 20mg at bedtime", notes: "Repeat fasting lipid panel in 6 weeks.", follow_up_date: "2026-12-27" }
    ],
    activity_history: [
      { timestamp: `${today} 08:30:00`, username: "admin", action: "SYSTEM_INIT", details: "Initialized hospital_management_db seed dataset" }
    ]
  };
}

export function loadDatabase() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) {
      const seed = createSeedDatabase();
      saveDatabase(seed);
      return seed;
    }
    const parsed = JSON.parse(raw);
    if (!parsed || !Array.isArray(parsed.patients) || !Array.isArray(parsed.doctors)) {
      const seed = createSeedDatabase();
      saveDatabase(seed);
      return seed;
    }
    return parsed;
  } catch {
    return createSeedDatabase();
  }
}

export function saveDatabase(db) {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(db));
}

export function resetDatabase() {
  const seed = createSeedDatabase();
  saveDatabase(seed);
  return seed;
}

export async function sha256Hex(message) {
  if (window.crypto && window.crypto.subtle) {
    const msgBuffer = new TextEncoder().encode(message);
    const hashBuffer = await window.crypto.subtle.digest("SHA-256", msgBuffer);
    const hashArray = Array.from(new Uint8Array(hashBuffer));
    return hashArray.map((b) => b.toString(16).padStart(2, "0")).join("");
  }
  // Fallback pure JS SHA-256 for insecure contexts
  const K = [
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
  ];
  const rotr = (x, n) => (x >>> n) | (x << (32 - n));
  const bytes = Array.from(new TextEncoder().encode(message));
  const bitLen = bytes.length * 8;
  bytes.push(0x80);
  while (bytes.length % 64 !== 56) bytes.push(0);
  for (let i = 7; i >= 0; i--) bytes.push((bitLen / Math.pow(2, i * 8)) & 0xff);
  const h = [0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19];
  for (let c = 0; c < bytes.length; c += 64) {
    const w = new Array(64).fill(0);
    for (let i = 0; i < 16; i++) {
      w[i] = (bytes[c + i * 4] << 24) | (bytes[c + i * 4 + 1] << 16) | (bytes[c + i * 4 + 2] << 8) | bytes[c + i * 4 + 3];
    }
    for (let i = 16; i < 64; i++) {
      const s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >>> 3);
      const s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >>> 10);
      w[i] = (w[i - 16] + s0 + w[i - 7] + s1) | 0;
    }
    let [a, b, c0, d, e, f, g, hh] = h;
    for (let i = 0; i < 64; i++) {
      const S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const ch = (e & f) ^ (~e & g);
      const t1 = (hh + S1 + ch + K[i] + w[i]) | 0;
      const S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const maj = (a & b) ^ (a & c0) ^ (b & c0);
      const t2 = (S0 + maj) | 0;
      hh = g; g = f; f = e; e = (d + t1) | 0; d = c0; c0 = b; b = a; a = (t1 + t2) | 0;
    }
    h[0] = (h[0] + a) | 0; h[1] = (h[1] + b) | 0; h[2] = (h[2] + c0) | 0; h[3] = (h[3] + d) | 0;
    h[4] = (h[4] + e) | 0; h[5] = (h[5] + f) | 0; h[6] = (h[6] + g) | 0; h[7] = (h[7] + hh) | 0;
  }
  return h.map((v) => (v >>> 0).toString(16).padStart(8, "0")).join("");
}

function escapeCsv(v) {
  return `"${String(v ?? "").replace(/"/g, '""')}"`;
}

function escapeSql(v) {
  return String(v ?? "")
    .replace(/\\/g, "\\\\")
    .replace(/'/g, "\\'")
    .replace(/\n/g, "\\n");
}

export function exportDatabaseAsCsv(db) {
  const lines = [
    "# HOSPITAL MANAGEMENT SYSTEM CSV BACKUP",
    `# Generated: ${new Date().toISOString()}`,
    "",
    "[DEPARTMENTS]",
    "department_id,name,location,head_doctor_name,phone_ext",
    ...db.departments.map((d) => [d.department_id, escapeCsv(d.name), escapeCsv(d.location), escapeCsv(d.head_doctor_name), escapeCsv(d.phone_ext)].join(",")),
    "",
    "[DOCTORS]",
    "doctor_id,doctor_code,full_name,specialization,department_id,phone,email,consultation_fee,availability_status",
    ...db.doctors.map((d) => [d.doctor_id, escapeCsv(d.doctor_code), escapeCsv(d.full_name), escapeCsv(d.specialization), d.department_id, escapeCsv(d.phone), escapeCsv(d.email), d.consultation_fee, escapeCsv(d.availability_status)].join(",")),
    "",
    "[PATIENTS]",
    "patient_id,patient_code,full_name,age,gender,blood_group,phone,email,address,emergency_contact,registration_date",
    ...db.patients.map((p) => [p.patient_id, escapeCsv(p.patient_code), escapeCsv(p.full_name), p.age, escapeCsv(p.gender), escapeCsv(p.blood_group), escapeCsv(p.phone), escapeCsv(p.email), escapeCsv(p.address), escapeCsv(p.emergency_contact), escapeCsv(p.registration_date)].join(",")),
    "",
    "[APPOINTMENTS]",
    "appointment_id,appointment_code,patient_id,doctor_id,appointment_date,appointment_time,status,reason,queue_position",
    ...db.appointments.map((a) => [a.appointment_id, escapeCsv(a.appointment_code), a.patient_id, a.doctor_id, escapeCsv(a.appointment_date), escapeCsv(a.appointment_time), escapeCsv(a.status), escapeCsv(a.reason), a.queue_position].join(",")),
    "",
    "[MEDICAL_RECORDS]",
    "record_id,patient_id,doctor_id,appointment_id,visit_date,diagnosis,prescription,notes,follow_up_date",
    ...db.medical_records.map((r) => [r.record_id, r.patient_id, r.doctor_id, r.appointment_id ?? 0, escapeCsv(r.visit_date), escapeCsv(r.diagnosis), escapeCsv(r.prescription), escapeCsv(r.notes), escapeCsv(r.follow_up_date)].join(","))
  ];
  return lines.join("\n");
}

export function exportDatabaseAsSql(db) {
  const lines = [
    "-- Hospital Management System MySQL Backup",
    `-- Generated: ${new Date().toISOString()}`,
    "USE hospital_management_db;",
    "SET FOREIGN_KEY_CHECKS = 0;",
    "DELETE FROM medical_records; DELETE FROM appointments; DELETE FROM patients; DELETE FROM doctors; DELETE FROM departments;",
    ""
  ];
  db.departments.forEach((d) => {
    lines.push(`INSERT INTO departments (department_id, name, location, head_doctor_name, phone_ext) VALUES (${d.department_id}, '${escapeSql(d.name)}', '${escapeSql(d.location)}', ${d.head_doctor_name ? `'${escapeSql(d.head_doctor_name)}'` : "NULL"}, ${d.phone_ext ? `'${escapeSql(d.phone_ext)}'` : "NULL"});`);
  });
  db.doctors.forEach((d) => {
    lines.push(`INSERT INTO doctors (doctor_id, doctor_code, full_name, specialization, department_id, phone, email, consultation_fee, availability_status) VALUES (${d.doctor_id}, '${escapeSql(d.doctor_code)}', '${escapeSql(d.full_name)}', '${escapeSql(d.specialization)}', ${d.department_id}, '${escapeSql(d.phone)}', '${escapeSql(d.email)}', ${Number(d.consultation_fee).toFixed(2)}, '${escapeSql(d.availability_status)}');`);
  });
  db.patients.forEach((p) => {
    lines.push(`INSERT INTO patients (patient_id, patient_code, full_name, age, gender, blood_group, phone, email, address, emergency_contact, registration_date) VALUES (${p.patient_id}, '${escapeSql(p.patient_code)}', '${escapeSql(p.full_name)}', ${p.age}, '${escapeSql(p.gender)}', '${escapeSql(p.blood_group)}', '${escapeSql(p.phone)}', ${p.email ? `'${escapeSql(p.email)}'` : "NULL"}, '${escapeSql(p.address)}', '${escapeSql(p.emergency_contact)}', '${escapeSql(p.registration_date)}');`);
  });
  db.appointments.forEach((a) => {
    const t = a.appointment_time.length === 5 ? `${a.appointment_time}:00` : a.appointment_time;
    lines.push(`INSERT INTO appointments (appointment_id, appointment_code, patient_id, doctor_id, appointment_date, appointment_time, status, reason, queue_position) VALUES (${a.appointment_id}, '${escapeSql(a.appointment_code)}', ${a.patient_id}, ${a.doctor_id}, '${escapeSql(a.appointment_date)}', '${escapeSql(t)}', '${escapeSql(a.status)}', '${escapeSql(a.reason)}', ${a.queue_position});`);
  });
  db.medical_records.forEach((r) => {
    lines.push(`INSERT INTO medical_records (record_id, patient_id, doctor_id, appointment_id, visit_date, diagnosis, prescription, notes, follow_up_date) VALUES (${r.record_id}, ${r.patient_id}, ${r.doctor_id}, ${r.appointment_id || "NULL"}, '${escapeSql(r.visit_date)}', '${escapeSql(r.diagnosis)}', '${escapeSql(r.prescription)}', ${r.notes ? `'${escapeSql(r.notes)}'` : "NULL"}, ${r.follow_up_date ? `'${escapeSql(r.follow_up_date)}'` : "NULL"});`);
  });
  lines.push("SET FOREIGN_KEY_CHECKS = 1;");
  return lines.join("\n");
}
