import { ActivityStack, Algorithms, AppointmentQueue, PatientLinkedList } from "./dsa.js";
import {
  exportDatabaseAsCsv,
  exportDatabaseAsSql,
  loadDatabase,
  resetDatabase,
  saveDatabase,
  sha256Hex
} from "./storage.js";

// ============================================================================
// Application State
// ============================================================================
let db = loadDatabase();
let currentUser = null;
let activeTab = "dashboard";

const patientList = new PatientLinkedList();
const waitingQueue = new AppointmentQueue();
const activityStack = new ActivityStack(200);

// UI filter/sort state
let patientSearch = "";
let patientSortMode = "id_asc";
let doctorSearch = "";
let doctorDeptFilter = "ALL";
let doctorStatusFilter = "ALL";
let apptSearch = "";
let apptStatusFilter = "ALL";
let recordSearch = "";
let lastDsaBenchmark = null;

// ============================================================================
// Helpers & Security
// ============================================================================
function esc(str) {
  return String(str ?? "")
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#39;");
}

function nowTimestamp() {
  const d = new Date();
  const pad = (n) => String(n).padStart(2, "0");
  return `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())} ${pad(d.getHours())}:${pad(d.getMinutes())}:${pad(d.getSeconds())}`;
}

function todayDate() {
  return new Date().toISOString().slice(0, 10);
}

function nextId(arr, key) {
  return arr.reduce((m, item) => Math.max(m, Number(item[key]) || 0), 0) + 1;
}

function formatCode(prefix, num) {
  return `${prefix}-${String(1000 + num).padStart(4, "0")}`;
}

function getDeptName(deptId) {
  const d = db.departments.find((x) => x.department_id === Number(deptId));
  return d ? d.name : "General";
}

function getPatientName(patientId) {
  const p = db.patients.find((x) => x.patient_id === Number(patientId));
  return p ? p.full_name : `Patient #${patientId}`;
}

function getDoctorName(doctorId) {
  const d = db.doctors.find((x) => x.doctor_id === Number(doctorId));
  return d ? d.full_name : `Doctor #${doctorId}`;
}

function statusBadge(status) {
  const s = String(status || "").toUpperCase();
  if (["AVAILABLE", "COMPLETED", "ADMIN"].includes(s)) return `<span class="badge badge-green">${esc(s)}</span>`;
  if (["WAITING", "BUSY", "DOCTOR"].includes(s)) return `<span class="badge badge-yellow">${esc(s)}</span>`;
  if (["IN_PROGRESS", "SCHEDULED", "RECEPTIONIST"].includes(s)) return `<span class="badge badge-blue">${esc(s)}</span>`;
  if (["CANCELLED", "ON_LEAVE"].includes(s)) return `<span class="badge badge-red">${esc(s)}</span>`;
  return `<span class="badge badge-gray">${esc(s)}</span>`;
}

function toast(message, type = "info") {
  const box = document.getElementById("toast-container");
  const el = document.createElement("div");
  el.className = `toast ${type}`;
  el.textContent = message;
  box.appendChild(el);
  setTimeout(() => el.remove(), 3400);
}

// ============================================================================
// Sync In-Memory DSA Structures with Persisted DB
// ============================================================================
function syncDSAFromDB() {
  patientList.clear();
  for (const p of db.patients) {
    patientList.insertBack(p);
  }

  waitingQueue.clear();
  const waitingAppts = db.appointments
    .filter((a) => a.status === "WAITING")
    .sort((a, b) => (a.queue_position - b.queue_position) || (a.appointment_id - b.appointment_id));
  for (const a of waitingAppts) {
    waitingQueue.enqueue(a);
  }

  activityStack.loadFromArrayOldestFirst(db.activity_history || []);
  updateTopPills();
}

function updateTopPills() {
  const llEl = document.getElementById("pill-ll");
  const qEl = document.getElementById("pill-q");
  const stEl = document.getElementById("pill-st");
  if (llEl) llEl.textContent = String(patientList.size ? patientList.size() : patientList.count);
  if (qEl) qEl.textContent = String(waitingQueue.size());
  if (stEl) stEl.textContent = String(activityStack.size());
}

function persistAndLog(action, details) {
  if (action && currentUser) {
    activityStack.push({
      timestamp: nowTimestamp(),
      username: currentUser.username,
      action,
      details
    });
    db.activity_history = activityStack.toArray();
  }
  saveDatabase(db);
  syncDSAFromDB();
}

// ============================================================================
// Modal & Confirmation Helpers
// ============================================================================
function openModal(title, html, onReady) {
  document.getElementById("modal-title").textContent = title;
  const body = document.getElementById("modal-body");
  body.innerHTML = html;
  document.getElementById("modal-overlay").classList.remove("hidden");
  if (onReady) onReady(body);
}

function closeModal() {
  document.getElementById("modal-overlay").classList.add("hidden");
  document.getElementById("modal-body").innerHTML = "";
}

function confirmModal(title, message, onConfirm, confirmLabel = "Confirm Delete") {
  openModal(
    title,
    `<p style="color:#334155;margin-bottom:14px;">${esc(message)}</p>
     <div class="modal-actions">
       <button type="button" class="btn btn-outline" id="cm-cancel">Cancel</button>
       <button type="button" class="btn btn-danger" id="cm-ok">${esc(confirmLabel)}</button>
     </div>`,
    (body) => {
      body.querySelector("#cm-cancel").onclick = closeModal;
      body.querySelector("#cm-ok").onclick = () => {
        closeModal();
        onConfirm();
      };
    }
  );
}

// ============================================================================
// Role Permissions & Navigation
// ============================================================================
function getNavItemsForRole(role) {
  const qCount = waitingQueue.size();
  const base = [
    { id: "dashboard", label: "Dashboard" },
    { id: "patients", label: "Patients", count: db.patients.length },
    { id: "doctors", label: "Doctors", count: db.doctors.length },
    { id: "appointments", label: "Appointments", count: db.appointments.length },
    { id: "queue", label: "Waiting Queue (FIFO)", count: qCount },
    { id: "records", label: "Medical Records", count: db.medical_records.length },
    { id: "reports", label: "Reports & Analytics" },
    { id: "activity", label: "Activity Stack (LIFO)", count: activityStack.size() },
    { id: "dsa", label: "DSA Explorer" }
  ];
  if (role === "ADMIN") {
    base.push({ id: "admin", label: "Departments & Users" });
    base.push({ id: "backup", label: "Backups & Data" });
  } else {
    base.push({ id: "backup", label: "Export Backups" });
  }
  return base;
}

function canEditDoctors() {
  return currentUser && currentUser.role === "ADMIN";
}

function canDeleteEntities() {
  return currentUser && (currentUser.role === "ADMIN" || currentUser.role === "RECEPTIONIST");
}

function canEditMedicalRecords() {
  return currentUser && (currentUser.role === "ADMIN" || currentUser.role === "DOCTOR");
}

function renderSidebar() {
  const nav = document.getElementById("sidebar-nav");
  const items = getNavItemsForRole(currentUser.role);
  nav.innerHTML = items
    .map(
      (item) => `
      <button type="button" class="nav-item ${activeTab === item.id ? "active" : ""}" data-tab="${item.id}">
        <span>${esc(item.label)}</span>
        ${item.count !== undefined ? `<span class="nav-count">${item.count}</span>` : ""}
      </button>`
    )
    .join("");

  nav.querySelectorAll(".nav-item").forEach((btn) => {
    btn.onclick = () => {
      activeTab = btn.dataset.tab;
      closeMobileSidebar();
      renderApp();
    };
  });
}

function closeMobileSidebar() {
  document.getElementById("sidebar").classList.remove("open");
  document.getElementById("sidebar-backdrop").classList.add("hidden");
}

// ============================================================================
// Statistics Computation
// ============================================================================
function computeStats() {
  const today = todayDate();
  const doctorFeeMap = new Map(db.doctors.map((d) => [d.doctor_id, Number(d.consultation_fee)]));
  const completedRevenue = db.appointments
    .filter((a) => a.status === "COMPLETED")
    .reduce((sum, a) => sum + (doctorFeeMap.get(a.doctor_id) || 0), 0);

  return {
    totalPatients: db.patients.length,
    totalDoctors: db.doctors.length,
    availableDoctors: db.doctors.filter((d) => d.availability_status === "AVAILABLE").length,
    totalDepartments: db.departments.length,
    totalAppointments: db.appointments.length,
    waitingCount: db.appointments.filter((a) => a.status === "WAITING").length,
    scheduledCount: db.appointments.filter((a) => a.status === "SCHEDULED").length,
    inProgressCount: db.appointments.filter((a) => a.status === "IN_PROGRESS").length,
    completedCount: db.appointments.filter((a) => a.status === "COMPLETED").length,
    cancelledCount: db.appointments.filter((a) => a.status === "CANCELLED").length,
    todaysVisits: db.appointments.filter((a) => a.appointment_date === today).length,
    totalRecords: db.medical_records.length,
    completedRevenue
  };
}

// ============================================================================
// 1. Role-Specific Dashboards
// ============================================================================
function renderDashboard() {
  const s = computeStats();
  const nextWaiting = waitingQueue.peek();
  const role = currentUser.role;

  let roleBanner = "";
  let quickActions = "";

  if (role === "ADMIN") {
    roleBanner = "Administrator Overview — Full hospital analytics, staff & department management, backups, and DSA telemetry.";
    quickActions = `
      <button class="btn btn-primary" id="qa-add-pat">+ Register Patient</button>
      <button class="btn btn-outline" id="qa-add-doc">+ Add Doctor</button>
      <button class="btn btn-outline" id="qa-book-appt">+ Book Appointment</button>
      <button class="btn btn-success" id="qa-call-next">Call Next Waiting Patient</button>
    `;
  } else if (role === "DOCTOR") {
    const myDoc = db.doctors.find((d) => d.doctor_id === currentUser.doctor_id) || db.doctors[0];
    const myAppts = myDoc ? db.appointments.filter((a) => a.doctor_id === myDoc.doctor_id) : [];
    roleBanner = `Doctor Portal (${myDoc ? esc(myDoc.full_name) : esc(currentUser.full_name)}) — ${myAppts.length} assigned appointment(s), clinical records, and patient queue.`;
    quickActions = `
      <button class="btn btn-primary" id="qa-add-rec">+ Add Medical Record</button>
      <button class="btn btn-success" id="qa-call-next">Call Next Patient from Queue</button>
      <button class="btn btn-outline" id="qa-view-appts">View Appointments</button>
    `;
  } else {
    roleBanner = "Reception Desk — Patient intake, appointment booking, doctor availability, and live FIFO waiting queue management.";
    quickActions = `
      <button class="btn btn-primary" id="qa-add-pat">+ Register Patient</button>
      <button class="btn btn-outline" id="qa-book-appt">+ Schedule / Queue Appointment</button>
      <button class="btn btn-success" id="qa-call-next">Advance Waiting Queue</button>
    `;
  }

  const recentStack = activityStack.toArray().slice(0, 5);
  const waitingList = waitingQueue.toArray();

  const html = `
    <div class="panel" style="background:linear-gradient(135deg,#0284c7,#0f766e);color:#fff;border:none;">
      <div style="display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:12px;">
        <div>
          <div style="font-size:12px;text-transform:uppercase;opacity:.85;font-weight:700;">${esc(role)} DASHBOARD</div>
          <h3 style="font-size:1.25rem;margin:2px 0;">Welcome back, ${esc(currentUser.full_name)}</h3>
          <p style="font-size:13.5px;opacity:.92;">${roleBanner}</p>
        </div>
        <div class="toolbar-group">${quickActions}</div>
      </div>
    </div>

    <div class="kpi-grid">
      <div class="kpi-card">
        <div class="kpi-label">Registered Patients</div>
        <div class="kpi-value">${s.totalPatients}</div>
        <div class="kpi-meta">Singly Linked List nodes: ${patientList.countRecursive()}</div>
      </div>
      <div class="kpi-card">
        <div class="kpi-label">Active Doctors</div>
        <div class="kpi-value">${s.totalDoctors}</div>
        <div class="kpi-meta">${s.availableDoctors} available across ${s.totalDepartments} departments</div>
      </div>
      <div class="kpi-card">
        <div class="kpi-label">Waiting Queue (FIFO)</div>
        <div class="kpi-value">${s.waitingCount}</div>
        <div class="kpi-meta">${s.inProgressCount} in progress &middot; ${s.scheduledCount} scheduled</div>
      </div>
      <div class="kpi-card">
        <div class="kpi-label">Medical Records</div>
        <div class="kpi-value">${s.totalRecords}</div>
        <div class="kpi-meta">${s.completedCount} completed visits</div>
      </div>
      <div class="kpi-card">
        <div class="kpi-label">Completed Revenue</div>
        <div class="kpi-value">$${s.completedRevenue.toFixed(2)}</div>
        <div class="kpi-meta">From completed consultations</div>
      </div>
    </div>

    <div class="grid-2">
      <div class="panel">
        <div class="panel-header">
          <div class="panel-title">Live FIFO Waiting Queue</div>
          <button class="btn btn-sm btn-outline" id="dash-open-queue">Manage Queue</button>
        </div>
        ${
          nextWaiting
            ? `<div style="padding:10px 12px;background:#e0f2fe;border-radius:8px;margin-bottom:12px;font-size:13px;">
                 <strong>Next in Queue (Peek):</strong> ${esc(nextWaiting.appointment_code)} &mdash;
                 ${esc(getPatientName(nextWaiting.patient_id))} &rarr; ${esc(getDoctorName(nextWaiting.doctor_id))}
               </div>`
            : `<p style="color:var(--muted);font-size:13.5px;">Waiting queue is empty.</p>`
        }
        ${renderWaitingMiniTable(waitingList)}
      </div>

      <div class="panel">
        <div class="panel-header">
          <div class="panel-title">Recent Activity Stack (LIFO Top 5)</div>
          <button class="btn btn-sm btn-outline" id="dash-open-stack">View Full Stack</button>
        </div>
        <div class="stack-list">
          ${
            recentStack.length
              ? recentStack
                  .map(
                    (e, idx) => `
                  <div class="stack-card ${idx === 0 ? "top-node" : ""}">
                    <div>
                      <strong style="font-size:13px;">${esc(e.action)}</strong>
                      <div style="font-size:12px;color:var(--muted);">${esc(e.details)}</div>
                    </div>
                    <div style="text-align:right;font-size:11.5px;color:var(--muted);">
                      <div>${esc(e.username)}</div>
                      <div>${esc(e.timestamp)}</div>
                    </div>
                  </div>`
                  )
                  .join("")
              : `<p style="color:var(--muted);">No activity yet.</p>`
          }
        </div>
      </div>
    </div>

    <div class="grid-2">
      <div class="panel">
        <div class="panel-header"><div class="panel-title">Department Appointment Workload</div></div>
        ${renderDepartmentBars()}
      </div>
      <div class="panel">
        <div class="panel-header"><div class="panel-title">Appointment Status Breakdown</div></div>
        ${renderStatusBars(s)}
      </div>
    </div>
  `;

  const content = document.getElementById("main-content");
  content.innerHTML = html;

  const qaAddPat = document.getElementById("qa-add-pat");
  if (qaAddPat) qaAddPat.onclick = () => openPatientFormModal();
  const qaAddDoc = document.getElementById("qa-add-doc");
  if (qaAddDoc) qaAddDoc.onclick = () => openDoctorFormModal();
  const qaBook = document.getElementById("qa-book-appt");
  if (qaBook) qaBook.onclick = () => openAppointmentFormModal();
  const qaRec = document.getElementById("qa-add-rec");
  if (qaRec) qaRec.onclick = () => openMedicalRecordModal();
  const qaAppts = document.getElementById("qa-view-appts");
  if (qaAppts) qaAppts.onclick = () => { activeTab = "appointments"; renderApp(); };
  const qaCall = document.getElementById("qa-call-next");
  if (qaCall) qaCall.onclick = () => handleCallNextPatient();

  document.getElementById("dash-open-queue").onclick = () => { activeTab = "queue"; renderApp(); };
  document.getElementById("dash-open-stack").onclick = () => { activeTab = "activity"; renderApp(); };
}

function renderWaitingMiniTable(list) {
  if (!list.length) return "";
  return `
    <div class="table-wrap">
      <table>
        <thead><tr><th>Pos</th><th>Code</th><th>Patient</th><th>Doctor</th><th>Time</th></tr></thead>
        <tbody>
          ${list
            .slice(0, 5)
            .map(
              (a, i) => `
            <tr>
              <td><strong>#${i + 1}</strong></td>
              <td>${esc(a.appointment_code)}</td>
              <td>${esc(getPatientName(a.patient_id))}</td>
              <td>${esc(getDoctorName(a.doctor_id))}</td>
              <td>${esc(a.appointment_time)}</td>
            </tr>`
            )
            .join("")}
        </tbody>
      </table>
    </div>
  `;
}

function renderDepartmentBars() {
  const rows = db.departments.map((dep) => {
    const docIds = new Set(db.doctors.filter((d) => d.department_id === dep.department_id).map((d) => d.doctor_id));
    const apptCount = db.appointments.filter((a) => docIds.has(a.doctor_id)).length;
    return { name: dep.name, doctors: docIds.size, appts: apptCount };
  });
  const maxVal = Math.max(1, ...rows.map((r) => r.appts));
  return `<div class="bar-list">
    ${rows
      .map(
        (r) => `
      <div>
        <div class="bar-item-head">
          <span>${esc(r.name)} (${r.doctors} doctors)</span>
          <strong>${r.appts} appts</strong>
        </div>
        <div class="bar-track"><div class="bar-fill" style="width:${Math.round((r.appts / maxVal) * 100)}%"></div></div>
      </div>`
      )
      .join("")}
  </div>`;
}

function renderStatusBars(s) {
  const items = [
    { label: "Waiting", count: s.waitingCount, color: "#f59e0b" },
    { label: "Scheduled", count: s.scheduledCount, color: "#0284c7" },
    { label: "In Progress", count: s.inProgressCount, color: "#7c3aed" },
    { label: "Completed", count: s.completedCount, color: "#16a34a" },
    { label: "Cancelled", count: s.cancelledCount, color: "#dc2626" }
  ];
  const total = Math.max(1, s.totalAppointments);
  return `<div class="bar-list">
    ${items
      .map(
        (it) => `
      <div>
        <div class="bar-item-head">
          <span>${it.label}</span>
          <strong>${it.count} (${Math.round((it.count / total) * 100)}%)</strong>
        </div>
        <div class="bar-track"><div class="bar-fill" style="width:${Math.round((it.count / total) * 100)}%;background:${it.color};"></div></div>
      </div>`
      )
      .join("")}
  </div>`;
}

// ============================================================================
// 2. Patient Management (Linked List + Sort/Search + CRUD)
// ============================================================================
function renderPatientsView() {
  const linearRes = patientList.searchByKeywordLinear(patientSearch);
  let rows = linearRes.matches;

  let sortInfo = "";
  if (patientSortMode === "age_asc") {
    const res = Algorithms.bubbleSort(rows, (p) => p.age, true);
    rows = res.sorted;
    sortInfo = `Bubble Sort (Age Asc): ${res.comparisons} comparisons, ${res.swaps} swaps`;
  } else if (patientSortMode === "name_asc") {
    const res = Algorithms.bubbleSort(rows, (p) => p.full_name.toLowerCase(), true);
    rows = res.sorted;
    sortInfo = `Bubble Sort (Name A-Z): ${res.comparisons} comparisons, ${res.swaps} swaps`;
  } else if (patientSortMode === "id_asc") {
    const res = Algorithms.selectionSort(rows, (p) => p.patient_id, true);
    rows = res.sorted;
    sortInfo = `Selection Sort (ID Asc): ${res.comparisons} comparisons, ${res.swaps} swaps`;
  } else if (patientSortMode === "reverse_rec") {
    rows = patientList.toArrayReverseRecursive().filter((p) =>
      rows.some((m) => m.patient_id === p.patient_id)
    );
    sortInfo = `Recursive Reverse Linked List Traversal (${rows.length} nodes)`;
  }

  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="toolbar">
        <div class="toolbar-group">
          <input id="pat-search" class="search-input" type="search" placeholder="Linear search name, code, phone, blood..." value="${esc(patientSearch)}" />
          <select id="pat-sort" style="width:auto;">
            <option value="id_asc" ${patientSortMode === "id_asc" ? "selected" : ""}>Selection Sort: ID Asc</option>
            <option value="age_asc" ${patientSortMode === "age_asc" ? "selected" : ""}>Bubble Sort: Age Asc</option>
            <option value="name_asc" ${patientSortMode === "name_asc" ? "selected" : ""}>Bubble Sort: Name A-Z</option>
            <option value="reverse_rec" ${patientSortMode === "reverse_rec" ? "selected" : ""}>Recursion: Reverse List</option>
          </select>
        </div>
        <div class="toolbar-group">
          <button class="btn btn-outline" id="btn-pat-binsearch">Binary Search ID</button>
          <button class="btn btn-primary" id="btn-pat-add">+ Add Patient</button>
        </div>
      </div>

      <div style="font-size:12.5px;color:var(--muted);margin-bottom:10px;">
        Singly Linked List count (recursive): <strong>${patientList.countRecursive()}</strong> &middot;
        Linear search scanned <strong>${linearRes.comparisons}</strong> node(s) &middot;
        ${esc(sortInfo)}
      </div>

      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>ID</th><th>Code</th><th>Full Name</th><th>Age</th><th>Gender</th>
              <th>Blood</th><th>Phone</th><th>Reg Date</th><th>Actions</th>
            </tr>
          </thead>
          <tbody>
            ${
              rows.length
                ? rows
                    .map(
                      (p) => `
                  <tr>
                    <td>${p.patient_id}</td>
                    <td><strong>${esc(p.patient_code)}</strong></td>
                    <td>${esc(p.full_name)}</td>
                    <td>${p.age}</td>
                    <td>${esc(p.gender)}</td>
                    <td><span class="badge badge-red">${esc(p.blood_group)}</span></td>
                    <td>${esc(p.phone)}</td>
                    <td>${esc(p.registration_date)}</td>
                    <td class="actions-cell">
                      <button class="btn btn-sm btn-outline" data-pat-view="${p.patient_id}">Profile</button>
                      <button class="btn btn-sm btn-outline" data-pat-edit="${p.patient_id}">Edit</button>
                      ${
                        canDeleteEntities()
                          ? `<button class="btn btn-sm btn-danger" data-pat-del="${p.patient_id}">Delete</button>`
                          : ""
                      }
                    </td>
                  </tr>`
                    )
                    .join("")
                : `<tr><td colspan="9" style="text-align:center;color:var(--muted);">No matching patients found.</td></tr>`
            }
          </tbody>
        </table>
      </div>
    </div>
  `;

  const searchInput = document.getElementById("pat-search");
  searchInput.oninput = (e) => {
    patientSearch = e.target.value;
    renderPatientsView();
    const el = document.getElementById("pat-search");
    el.focus();
    el.setSelectionRange(el.value.length, el.value.length);
  };
  document.getElementById("pat-sort").onchange = (e) => {
    patientSortMode = e.target.value;
    renderPatientsView();
  };
  document.getElementById("btn-pat-add").onclick = () => openPatientFormModal();
  document.getElementById("btn-pat-binsearch").onclick = () => openBinarySearchPatientModal();

  document.querySelectorAll("[data-pat-view]").forEach((b) => {
    b.onclick = () => openPatientProfileModal(Number(b.dataset.patView));
  });
  document.querySelectorAll("[data-pat-edit]").forEach((b) => {
    b.onclick = () => openPatientFormModal(Number(b.dataset.patEdit));
  });
  document.querySelectorAll("[data-pat-del]").forEach((b) => {
    b.onclick = () => deletePatientFlow(Number(b.dataset.patDel));
  });
}

function openBinarySearchPatientModal() {
  openModal(
    "Binary Search Patient by ID (O(log n))",
    `<form id="bs-form">
       <div class="form-group">
         <label for="bs-id">Target Patient ID</label>
         <input id="bs-id" type="number" min="1" required placeholder="e.g. 4" />
       </div>
       <div id="bs-result"></div>
       <div class="modal-actions">
         <button type="button" class="btn btn-outline" id="bs-close">Close</button>
         <button type="submit" class="btn btn-primary">Run Binary Search</button>
       </div>
     </form>`,
    (body) => {
      body.querySelector("#bs-close").onclick = closeModal;
      body.querySelector("#bs-form").onsubmit = (e) => {
        e.preventDefault();
        const id = Number(body.querySelector("#bs-id").value);
        const sorted = Algorithms.selectionSort(patientList.toArray(), (p) => p.patient_id, true);
        const res = Algorithms.binarySearchById(sorted.sorted, "patient_id", id);
        const box = body.querySelector("#bs-result");
        if (res.item) {
          box.innerHTML = `<div style="padding:12px;background:var(--success-soft);border-radius:8px;font-size:13px;">
            <strong>Found in ${res.comparisons} comparison(s)!</strong><br/>
            [${esc(res.item.patient_code)}] ${esc(res.item.full_name)} &middot; Age ${res.item.age} &middot; ${esc(res.item.blood_group)} &middot; ${esc(res.item.phone)}
          </div>`;
        } else {
          box.innerHTML = `<div class="form-error">Patient ID ${id} not found after ${res.comparisons} binary search comparisons.</div>`;
        }
      };
    }
  );
}

function openPatientProfileModal(patientId) {
  const p = db.patients.find((x) => x.patient_id === patientId);
  if (!p) return;
  const recs = db.medical_records.filter((r) => r.patient_id === patientId);
  const appts = db.appointments.filter((a) => a.patient_id === patientId);
  openModal(
    `Patient Profile — ${p.full_name}`,
    `<div style="display:grid;grid-template-columns:1fr 1fr;gap:8px 16px;font-size:13.5px;margin-bottom:16px;">
       <div><strong>Code:</strong> ${esc(p.patient_code)}</div>
       <div><strong>Blood Group:</strong> ${esc(p.blood_group)}</div>
       <div><strong>Age / Gender:</strong> ${p.age} / ${esc(p.gender)}</div>
       <div><strong>Phone:</strong> ${esc(p.phone)}</div>
       <div><strong>Emergency:</strong> ${esc(p.emergency_contact)}</div>
       <div><strong>Registered:</strong> ${esc(p.registration_date)}</div>
       <div style="grid-column:1/-1;"><strong>Email:</strong> ${esc(p.email || "-")}</div>
       <div style="grid-column:1/-1;"><strong>Address:</strong> ${esc(p.address)}</div>
     </div>
     <h4 style="margin-bottom:8px;">Appointments (${appts.length})</h4>
     ${appts.length ? `<ul style="padding-left:18px;font-size:13px;margin-bottom:14px;">${appts.map((a) => `<li>${esc(a.appointment_code)} (${esc(a.appointment_date)} ${esc(a.appointment_time)}) - ${esc(a.status)} with ${esc(getDoctorName(a.doctor_id))}</li>`).join("")}</ul>` : `<p style="font-size:13px;color:var(--muted);margin-bottom:12px;">No appointments.</p>`}
     <h4 style="margin-bottom:8px;">Medical Records (${recs.length})</h4>
     ${recs.length ? `<ul style="padding-left:18px;font-size:13px;">${recs.map((r) => `<li><strong>${esc(r.visit_date)}</strong> — ${esc(r.diagnosis)} (Rx: ${esc(r.prescription)})</li>`).join("")}</ul>` : `<p style="font-size:13px;color:var(--muted);">No medical records.</p>`}
    `
  );
}

function openPatientFormModal(patientId = null) {
  const existing = patientId ? db.patients.find((p) => p.patient_id === patientId) : null;
  const code = existing ? existing.patient_code : formatCode("PAT", nextId(db.patients, "patient_id"));
  openModal(
    existing ? `Edit Patient (${existing.patient_code})` : "Register New Patient",
    `<form id="pat-form">
      <div class="form-row">
        <div class="form-group"><label>Patient Code</label><input value="${esc(code)}" disabled /></div>
        <div class="form-group"><label>Full Name *</label><input id="pf-name" required minlength="2" value="${esc(existing?.full_name || "")}" /></div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Age *</label><input id="pf-age" type="number" min="0" max="130" required value="${existing ? existing.age : ""}" /></div>
        <div class="form-group"><label>Gender *</label>
          <select id="pf-gender">
            ${["Male", "Female", "Other"].map((g) => `<option ${existing?.gender === g ? "selected" : ""}>${g}</option>`).join("")}
          </select>
        </div>
        <div class="form-group"><label>Blood Group *</label>
          <select id="pf-blood">
            ${["O+", "O-", "A+", "A-", "B+", "B-", "AB+", "AB-"].map((bg) => `<option ${existing?.blood_group === bg ? "selected" : ""}>${bg}</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Phone *</label><input id="pf-phone" required value="${esc(existing?.phone || "")}" placeholder="555-1020" /></div>
        <div class="form-group"><label>Emergency Contact *</label><input id="pf-emerg" required value="${esc(existing?.emergency_contact || "")}" placeholder="555-9020" /></div>
      </div>
      <div class="form-group"><label>Email</label><input id="pf-email" type="email" value="${esc(existing?.email || "")}" /></div>
      <div class="form-group"><label>Address *</label><input id="pf-addr" required value="${esc(existing?.address || "")}" /></div>
      <div id="pf-err" class="form-error hidden"></div>
      <div class="modal-actions">
        <button type="button" class="btn btn-outline" id="pf-cancel">Cancel</button>
        <button type="submit" class="btn btn-primary">${existing ? "Save Changes" : "Create Patient"}</button>
      </div>
    </form>`,
    (body) => {
      body.querySelector("#pf-cancel").onclick = closeModal;
      body.querySelector("#pat-form").onsubmit = (e) => {
        e.preventDefault();
        const full_name = body.querySelector("#pf-name").value.trim();
        const age = Number(body.querySelector("#pf-age").value);
        const gender = body.querySelector("#pf-gender").value;
        const blood_group = body.querySelector("#pf-blood").value;
        const phone = body.querySelector("#pf-phone").value.trim();
        const emergency_contact = body.querySelector("#pf-emerg").value.trim();
        const email = body.querySelector("#pf-email").value.trim();
        const address = body.querySelector("#pf-addr").value.trim();

        if (full_name.length < 2 || age < 0 || age > 130 || phone.length < 7 || emergency_contact.length < 7 || !address) {
          const err = body.querySelector("#pf-err");
          err.textContent = "Please provide valid name, age (0-130), phone numbers (7+ chars), and address.";
          err.classList.remove("hidden");
          return;
        }

        if (existing) {
          Object.assign(existing, { full_name, age, gender, blood_group, phone, emergency_contact, email, address });
          persistAndLog("UPDATE_PATIENT", `Updated ${existing.patient_code} (${full_name})`);
          toast(`Patient ${existing.patient_code} updated.`, "success");
        } else {
          const newPatient = {
            patient_id: nextId(db.patients, "patient_id"),
            patient_code: code,
            full_name,
            age,
            gender,
            blood_group,
            phone,
            email,
            address,
            emergency_contact,
            registration_date: todayDate()
          };
          db.patients.push(newPatient);
          persistAndLog("ADD_PATIENT", `Added ${code} (${full_name})`);
          toast(`Patient ${code} registered.`, "success");
        }
        closeModal();
        renderApp();
      };
    }
  );
}

function deletePatientFlow(patientId) {
  const p = db.patients.find((x) => x.patient_id === patientId);
  if (!p) return;
  confirmModal(
    "Confirm Patient Deletion",
    `Delete ${p.full_name} (${p.patient_code})? This will also cascade-delete their appointments and medical records.`,
    () => {
      db.patients = db.patients.filter((x) => x.patient_id !== patientId);
      db.appointments = db.appointments.filter((a) => a.patient_id !== patientId);
      db.medical_records = db.medical_records.filter((r) => r.patient_id !== patientId);
      persistAndLog("DELETE_PATIENT", `Deleted ${p.patient_code} (${p.full_name}) + cascade records`);
      toast(`Patient ${p.patient_code} deleted.`, "warning");
      renderApp();
    }
  );
}

// ============================================================================
// 3. Doctor Management
// ============================================================================
function renderDoctorsView() {
  const q = doctorSearch.trim().toLowerCase();
  let rows = db.doctors.filter((d) => {
    const deptName = getDeptName(d.department_id).toLowerCase();
    const matchQ =
      !q ||
      d.full_name.toLowerCase().includes(q) ||
      d.doctor_code.toLowerCase().includes(q) ||
      d.specialization.toLowerCase().includes(q) ||
      deptName.includes(q);
    const matchDept = doctorDeptFilter === "ALL" || d.department_id === Number(doctorDeptFilter);
    const matchStatus = doctorStatusFilter === "ALL" || d.availability_status === doctorStatusFilter;
    return matchQ && matchDept && matchStatus;
  });

  const sorted = Algorithms.selectionSort(rows, (d) => Number(d.consultation_fee), true);
  const totalFeeSum = Algorithms.sumDoctorFeesRecursive(rows, 0);

  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="toolbar">
        <div class="toolbar-group">
          <input id="doc-search" class="search-input" type="search" placeholder="Search doctor, code, specialization..." value="${esc(doctorSearch)}" />
          <select id="doc-dept-filter" style="width:auto;">
            <option value="ALL">All Departments</option>
            ${db.departments.map((dep) => `<option value="${dep.department_id}" ${doctorDeptFilter === String(dep.department_id) ? "selected" : ""}>${esc(dep.name)}</option>`).join("")}
          </select>
          <select id="doc-status-filter" style="width:auto;">
            <option value="ALL">All Statuses</option>
            ${["AVAILABLE", "BUSY", "ON_LEAVE"].map((st) => `<option value="${st}" ${doctorStatusFilter === st ? "selected" : ""}>${st}</option>`).join("")}
          </select>
        </div>
        ${canEditDoctors() ? `<button class="btn btn-primary" id="btn-doc-add">+ Add Doctor</button>` : ""}
      </div>

      <div style="font-size:12.5px;color:var(--muted);margin-bottom:10px;">
        Sorted by Consultation Fee via Selection Sort (${sorted.comparisons} comparisons, ${sorted.swaps} swaps) &middot;
        Recursive Total Consultation Fee Sum: <strong>$${totalFeeSum.toFixed(2)}</strong>
      </div>

      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>ID</th><th>Code</th><th>Doctor Name</th><th>Specialization</th>
              <th>Department</th><th>Phone</th><th>Fee</th><th>Status</th><th>Actions</th>
            </tr>
          </thead>
          <tbody>
            ${
              sorted.sorted.length
                ? sorted.sorted
                    .map(
                      (d) => `
                  <tr>
                    <td>${d.doctor_id}</td>
                    <td><strong>${esc(d.doctor_code)}</strong></td>
                    <td>${esc(d.full_name)}</td>
                    <td>${esc(d.specialization)}</td>
                    <td>${esc(getDeptName(d.department_id))}</td>
                    <td>${esc(d.phone)}</td>
                    <td>$${Number(d.consultation_fee).toFixed(2)}</td>
                    <td>${statusBadge(d.availability_status)}</td>
                    <td class="actions-cell">
                      ${
                        canEditDoctors()
                          ? `<button class="btn btn-sm btn-outline" data-doc-edit="${d.doctor_id}">Edit</button>
                             <button class="btn btn-sm btn-danger" data-doc-del="${d.doctor_id}">Delete</button>`
                          : `<span style="font-size:12px;color:var(--muted);">View only</span>`
                      }
                    </td>
                  </tr>`
                    )
                    .join("")
                : `<tr><td colspan="9" style="text-align:center;color:var(--muted);">No doctors match the filters.</td></tr>`
            }
          </tbody>
        </table>
      </div>
    </div>
  `;

  const ds = document.getElementById("doc-search");
  ds.oninput = (e) => {
    doctorSearch = e.target.value;
    renderDoctorsView();
    const el = document.getElementById("doc-search");
    el.focus();
    el.setSelectionRange(el.value.length, el.value.length);
  };
  document.getElementById("doc-dept-filter").onchange = (e) => { doctorDeptFilter = e.target.value; renderDoctorsView(); };
  document.getElementById("doc-status-filter").onchange = (e) => { doctorStatusFilter = e.target.value; renderDoctorsView(); };

  const addBtn = document.getElementById("btn-doc-add");
  if (addBtn) addBtn.onclick = () => openDoctorFormModal();
  document.querySelectorAll("[data-doc-edit]").forEach((b) => { b.onclick = () => openDoctorFormModal(Number(b.dataset.docEdit)); });
  document.querySelectorAll("[data-doc-del]").forEach((b) => { b.onclick = () => deleteDoctorFlow(Number(b.dataset.docDel)); });
}

function openDoctorFormModal(doctorId = null) {
  const existing = doctorId ? db.doctors.find((d) => d.doctor_id === doctorId) : null;
  const code = existing ? existing.doctor_code : formatCode("DOC", nextId(db.doctors, "doctor_id"));
  openModal(
    existing ? `Edit Doctor (${existing.doctor_code})` : "Add New Doctor",
    `<form id="doc-form">
      <div class="form-row">
        <div class="form-group"><label>Doctor Code</label><input value="${esc(code)}" disabled /></div>
        <div class="form-group"><label>Full Name *</label><input id="df-name" required value="${esc(existing?.full_name || "")}" placeholder="Dr. Nadia Khan" /></div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Specialization *</label><input id="df-spec" required value="${esc(existing?.specialization || "")}" /></div>
        <div class="form-group"><label>Department *</label>
          <select id="df-dept">
            ${db.departments.map((dep) => `<option value="${dep.department_id}" ${existing?.department_id === dep.department_id ? "selected" : ""}>${esc(dep.name)}</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Phone *</label><input id="df-phone" required value="${esc(existing?.phone || "")}" /></div>
        <div class="form-group"><label>Email *</label><input id="df-email" type="email" required value="${esc(existing?.email || "")}" /></div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Consultation Fee ($) *</label><input id="df-fee" type="number" step="0.01" min="0" required value="${existing ? existing.consultation_fee : "100.00"}" /></div>
        <div class="form-group"><label>Availability *</label>
          <select id="df-status">
            ${["AVAILABLE", "BUSY", "ON_LEAVE"].map((st) => `<option ${existing?.availability_status === st ? "selected" : ""}>${st}</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="modal-actions">
        <button type="button" class="btn btn-outline" id="df-cancel">Cancel</button>
        <button type="submit" class="btn btn-primary">${existing ? "Save Changes" : "Add Doctor"}</button>
      </div>
    </form>`,
    (body) => {
      body.querySelector("#df-cancel").onclick = closeModal;
      body.querySelector("#doc-form").onsubmit = (e) => {
        e.preventDefault();
        const payload = {
          full_name: body.querySelector("#df-name").value.trim(),
          specialization: body.querySelector("#df-spec").value.trim(),
          department_id: Number(body.querySelector("#df-dept").value),
          phone: body.querySelector("#df-phone").value.trim(),
          email: body.querySelector("#df-email").value.trim(),
          consultation_fee: Number(body.querySelector("#df-fee").value),
          availability_status: body.querySelector("#df-status").value
        };
        if (existing) {
          Object.assign(existing, payload);
          persistAndLog("UPDATE_DOCTOR", `Updated ${existing.doctor_code} (${payload.full_name})`);
          toast(`Doctor ${existing.doctor_code} updated.`, "success");
        } else {
          db.doctors.push({
            doctor_id: nextId(db.doctors, "doctor_id"),
            doctor_code: code,
            ...payload
          });
          persistAndLog("ADD_DOCTOR", `Added ${code} (${payload.full_name})`);
          toast(`Doctor ${code} added.`, "success");
        }
        closeModal();
        renderApp();
      };
    }
  );
}

function deleteDoctorFlow(doctorId) {
  const doc = db.doctors.find((d) => d.doctor_id === doctorId);
  if (!doc) return;
  const hasRefs = db.appointments.some((a) => a.doctor_id === doctorId) || db.medical_records.some((r) => r.doctor_id === doctorId);
  if (hasRefs) {
    toast("Cannot delete doctor with existing appointments or medical records (FK RESTRICT). Set status to ON_LEAVE instead.", "error");
    return;
  }
  confirmModal(
    "Confirm Doctor Deletion",
    `Permanently remove ${doc.full_name} (${doc.doctor_code})?`,
    () => {
      db.doctors = db.doctors.filter((d) => d.doctor_id !== doctorId);
      persistAndLog("DELETE_DOCTOR", `Deleted ${doc.doctor_code} (${doc.full_name})`);
      toast(`Doctor ${doc.doctor_code} removed.`, "warning");
      renderApp();
    }
  );
}

// ============================================================================
// 4. Appointments & FIFO Waiting Queue
// ============================================================================
function renderAppointmentsView() {
  const q = apptSearch.trim().toLowerCase();
  const rows = db.appointments
    .filter((a) => {
      const pName = getPatientName(a.patient_id).toLowerCase();
      const dName = getDoctorName(a.doctor_id).toLowerCase();
      const matchQ = !q || a.appointment_code.toLowerCase().includes(q) || pName.includes(q) || dName.includes(q) || a.reason.toLowerCase().includes(q);
      const matchStatus = apptStatusFilter === "ALL" || a.status === apptStatusFilter;
      return matchQ && matchStatus;
    })
    .sort((a, b) => b.appointment_date.localeCompare(a.appointment_date) || a.appointment_time.localeCompare(b.appointment_time));

  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="toolbar">
        <div class="toolbar-group">
          <input id="appt-search" class="search-input" type="search" placeholder="Search code, patient, doctor, reason..." value="${esc(apptSearch)}" />
          <select id="appt-status-filter" style="width:auto;">
            <option value="ALL">All Statuses</option>
            ${["WAITING", "SCHEDULED", "IN_PROGRESS", "COMPLETED", "CANCELLED"].map((s) => `<option ${apptStatusFilter === s ? "selected" : ""}>${s}</option>`).join("")}
          </select>
        </div>
        <button class="btn btn-primary" id="btn-book-appt">+ Book Appointment</button>
      </div>

      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>Code</th><th>Patient</th><th>Doctor</th><th>Date</th><th>Time</th>
              <th>Status</th><th>Queue #</th><th>Reason</th><th>Actions</th>
            </tr>
          </thead>
          <tbody>
            ${
              rows.length
                ? rows
                    .map(
                      (a) => `
                  <tr>
                    <td><strong>${esc(a.appointment_code)}</strong></td>
                    <td>${esc(getPatientName(a.patient_id))}</td>
                    <td>${esc(getDoctorName(a.doctor_id))}</td>
                    <td>${esc(a.appointment_date)}</td>
                    <td>${esc(a.appointment_time)}</td>
                    <td>${statusBadge(a.status)}</td>
                    <td>${a.queue_position > 0 ? `#${a.queue_position}` : "-"}</td>
                    <td class="wrap">${esc(a.reason)}</td>
                    <td class="actions-cell">
                      <button class="btn btn-sm btn-outline" data-appt-edit="${a.appointment_id}">Update</button>
                      ${
                        a.status !== "CANCELLED" && a.status !== "COMPLETED"
                          ? `<button class="btn btn-sm btn-danger" data-appt-cancel="${a.appointment_id}">Cancel</button>`
                          : ""
                      }
                    </td>
                  </tr>`
                    )
                    .join("")
                : `<tr><td colspan="9" style="text-align:center;color:var(--muted);">No appointments found.</td></tr>`
            }
          </tbody>
        </table>
      </div>
    </div>
  `;

  const as = document.getElementById("appt-search");
  as.oninput = (e) => {
    apptSearch = e.target.value;
    renderAppointmentsView();
    const el = document.getElementById("appt-search");
    el.focus();
    el.setSelectionRange(el.value.length, el.value.length);
  };
  document.getElementById("appt-status-filter").onchange = (e) => { apptStatusFilter = e.target.value; renderAppointmentsView(); };
  document.getElementById("btn-book-appt").onclick = () => openAppointmentFormModal();
  document.querySelectorAll("[data-appt-edit]").forEach((b) => { b.onclick = () => openAppointmentFormModal(Number(b.dataset.apptEdit)); });
  document.querySelectorAll("[data-appt-cancel]").forEach((b) => { b.onclick = () => cancelAppointmentFlow(Number(b.dataset.apptCancel)); });
}

function openAppointmentFormModal(apptId = null) {
  const existing = apptId ? db.appointments.find((a) => a.appointment_id === apptId) : null;
  const code = existing ? existing.appointment_code : formatCode("APT", nextId(db.appointments, "appointment_id"));
  openModal(
    existing ? `Update Appointment (${existing.appointment_code})` : "Book Appointment",
    `<form id="appt-form">
      <div class="form-row">
        <div class="form-group"><label>Patient *</label>
          <select id="af-pat" ${existing ? "disabled" : ""}>
            ${db.patients.map((p) => `<option value="${p.patient_id}" ${existing?.patient_id === p.patient_id ? "selected" : ""}>${esc(p.patient_code)} - ${esc(p.full_name)}</option>`).join("")}
          </select>
        </div>
        <div class="form-group"><label>Doctor *</label>
          <select id="af-doc">
            ${db.doctors.map((d) => `<option value="${d.doctor_id}" ${existing?.doctor_id === d.doctor_id ? "selected" : ""}>${esc(d.full_name)} (${esc(d.availability_status)})</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Date *</label><input id="af-date" type="date" required value="${esc(existing?.appointment_date || todayDate())}" /></div>
        <div class="form-group"><label>Time *</label><input id="af-time" type="time" required value="${esc((existing?.appointment_time || "10:00").slice(0, 5))}" /></div>
        <div class="form-group"><label>Status *</label>
          <select id="af-status">
            ${(existing ? ["WAITING", "SCHEDULED", "IN_PROGRESS", "COMPLETED", "CANCELLED"] : ["WAITING", "SCHEDULED"])
              .map((s) => `<option ${existing?.status === s ? "selected" : ""}>${s}</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="form-group"><label>Reason for Visit *</label><input id="af-reason" required value="${esc(existing?.reason || "")}" placeholder="e.g. Follow-up blood pressure review" /></div>
      <div class="modal-actions">
        <button type="button" class="btn btn-outline" id="af-cancel">Cancel</button>
        <button type="submit" class="btn btn-primary">${existing ? "Save Appointment" : "Confirm Booking"}</button>
      </div>
    </form>`,
    (body) => {
      body.querySelector("#af-cancel").onclick = closeModal;
      body.querySelector("#appt-form").onsubmit = (e) => {
        e.preventDefault();
        const doctor_id = Number(body.querySelector("#af-doc").value);
        const appointment_date = body.querySelector("#af-date").value;
        const appointment_time = body.querySelector("#af-time").value;
        const status = body.querySelector("#af-status").value;
        const reason = body.querySelector("#af-reason").value.trim();

        const maxQ = db.appointments
          .filter((a) => a.status === "WAITING")
          .reduce((m, a) => Math.max(m, Number(a.queue_position) || 0), 0);

        if (existing) {
          existing.doctor_id = doctor_id;
          existing.appointment_date = appointment_date;
          existing.appointment_time = appointment_time;
          existing.status = status;
          existing.reason = reason;
          existing.queue_position = status === "WAITING" ? (existing.queue_position || maxQ + 1) : 0;
          persistAndLog("UPDATE_APPT", `${existing.appointment_code} -> ${status}`);
          toast(`Appointment ${existing.appointment_code} updated.`, "success");
        } else {
          const patient_id = Number(body.querySelector("#af-pat").value);
          const newAppt = {
            appointment_id: nextId(db.appointments, "appointment_id"),
            appointment_code: code,
            patient_id,
            doctor_id,
            appointment_date,
            appointment_time,
            status,
            reason,
            queue_position: status === "WAITING" ? maxQ + 1 : 0
          };
          db.appointments.push(newAppt);
          persistAndLog("BOOK_APPT", `${code} for ${getPatientName(patient_id)} (${status})`);
          toast(`Appointment ${code} booked (${status}).`, "success");
        }
        closeModal();
        renderApp();
      };
    }
  );
}

function cancelAppointmentFlow(apptId) {
  const appt = db.appointments.find((a) => a.appointment_id === apptId);
  if (!appt) return;
  confirmModal(
    "Confirm Cancellation",
    `Cancel appointment ${appt.appointment_code} for ${getPatientName(appt.patient_id)}?`,
    () => {
      appt.status = "CANCELLED";
      appt.queue_position = 0;
      persistAndLog("CANCEL_APPT", `Cancelled ${appt.appointment_code}`);
      toast(`Appointment ${appt.appointment_code} cancelled.`, "warning");
      renderApp();
    },
    "Cancel Appointment"
  );
}

function handleCallNextPatient() {
  const next = waitingQueue.dequeue();
  if (!next) {
    toast("FIFO Waiting Queue is currently empty.", "warning");
    return;
  }
  const target = db.appointments.find((a) => a.appointment_id === next.appointment_id);
  if (target) {
    target.status = "IN_PROGRESS";
    target.queue_position = 0;
  }
  persistAndLog("DEQUEUE_APPT", `Called ${next.appointment_code} (${getPatientName(next.patient_id)})`);
  toast(`Called next patient: ${getPatientName(next.patient_id)} (${next.appointment_code})`, "success");
  renderApp();
}

function renderWaitingQueueView() {
  const queueItems = waitingQueue.toArray();
  const inProgress = db.appointments.filter((a) => a.status === "IN_PROGRESS");
  const next = waitingQueue.peek();

  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="panel-header">
        <div>
          <div class="panel-title">FIFO Patient Waiting Queue (Queue ADT)</div>
          <div style="font-size:12.5px;color:var(--muted);">Front = next patient to be called &middot; Rear = newly checked-in patients</div>
        </div>
        <div class="toolbar-group">
          <button class="btn btn-outline" id="q-add-btn">+ Enqueue Patient</button>
          <button class="btn btn-success" id="q-dequeue-btn" ${queueItems.length === 0 ? "disabled" : ""}>Call Next Patient (Dequeue)</button>
        </div>
      </div>

      ${
        next
          ? `<div style="padding:12px 14px;background:var(--primary-soft);border-radius:10px;margin-bottom:16px;font-size:13.5px;">
               <strong>FRONT (Peek):</strong> ${esc(next.appointment_code)} &mdash; <strong>${esc(getPatientName(next.patient_id))}</strong>
               with ${esc(getDoctorName(next.doctor_id))} &middot; Reason: ${esc(next.reason)}
             </div>`
          : `<div style="padding:12px 14px;background:var(--surface-alt);border-radius:10px;margin-bottom:16px;color:var(--muted);">Waiting queue is empty.</div>`
      }

      <div style="font-size:12px;font-weight:700;color:var(--muted);text-transform:uppercase;margin-bottom:6px;">Visual Linked Queue (Front &rarr; Rear)</div>
      <div class="dsa-chain">
        ${
          queueItems.length
            ? queueItems
                .map(
                  (a, idx) => `
                <div class="dsa-node">
                  <div><strong>#${idx + 1} ${esc(a.appointment_code)}</strong></div>
                  <div>${esc(getPatientName(a.patient_id))}</div>
                  <div style="font-size:11px;color:var(--muted);">${esc(getDoctorName(a.doctor_id))}</div>
                </div>
                ${idx < queueItems.length - 1 ? `<span class="dsa-arrow">&rarr;</span>` : ""}`
                )
                .join("")
            : `<span style="color:var(--muted);font-size:13px;">[ Empty Queue ]</span>`
        }
      </div>
    </div>

    <div class="panel">
      <div class="panel-header"><div class="panel-title">Currently In-Progress Consultations (${inProgress.length})</div></div>
      <div class="table-wrap">
        <table>
          <thead><tr><th>Code</th><th>Patient</th><th>Doctor</th><th>Reason</th><th>Action</th></tr></thead>
          <tbody>
            ${
              inProgress.length
                ? inProgress
                    .map(
                      (a) => `
                  <tr>
                    <td><strong>${esc(a.appointment_code)}</strong></td>
                    <td>${esc(getPatientName(a.patient_id))}</td>
                    <td>${esc(getDoctorName(a.doctor_id))}</td>
                    <td class="wrap">${esc(a.reason)}</td>
                    <td><button class="btn btn-sm btn-success" data-complete-appt="${a.appointment_id}">Mark Completed</button></td>
                  </tr>`
                    )
                    .join("")
                : `<tr><td colspan="5" style="text-align:center;color:var(--muted);">No consultations currently in progress.</td></tr>`
            }
          </tbody>
        </table>
      </div>
    </div>
  `;

  document.getElementById("q-add-btn").onclick = () => openAppointmentFormModal();
  const deqBtn = document.getElementById("q-dequeue-btn");
  if (deqBtn) deqBtn.onclick = () => handleCallNextPatient();

  document.querySelectorAll("[data-complete-appt]").forEach((b) => {
    b.onclick = () => {
      const appt = db.appointments.find((a) => a.appointment_id === Number(b.dataset.completeAppt));
      if (appt) {
        appt.status = "COMPLETED";
        persistAndLog("COMPLETE_APPT", `Completed ${appt.appointment_code} (${getPatientName(appt.patient_id)})`);
        toast(`${appt.appointment_code} marked COMPLETED.`, "success");
        renderApp();
      }
    };
  });
}

// ============================================================================
// 5. Medical Records
// ============================================================================
function renderMedicalRecordsView() {
  const q = recordSearch.trim().toLowerCase();
  const rows = db.medical_records
    .filter((r) => {
      const pName = getPatientName(r.patient_id).toLowerCase();
      const dName = getDoctorName(r.doctor_id).toLowerCase();
      return !q || pName.includes(q) || dName.includes(q) || r.diagnosis.toLowerCase().includes(q) || r.prescription.toLowerCase().includes(q);
    })
    .sort((a, b) => b.visit_date.localeCompare(a.visit_date) || b.record_id - a.record_id);

  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="toolbar">
        <input id="rec-search" class="search-input" type="search" placeholder="Search patient, doctor, diagnosis, Rx..." value="${esc(recordSearch)}" />
        ${canEditMedicalRecords() ? `<button class="btn btn-primary" id="btn-rec-add">+ Add Medical Record</button>` : ""}
      </div>

      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>ID</th><th>Visit Date</th><th>Patient</th><th>Doctor</th>
              <th>Diagnosis</th><th>Prescription</th><th>Follow-Up</th><th>Actions</th>
            </tr>
          </thead>
          <tbody>
            ${
              rows.length
                ? rows
                    .map(
                      (r) => `
                  <tr>
                    <td>${r.record_id}</td>
                    <td>${esc(r.visit_date)}</td>
                    <td><strong>${esc(getPatientName(r.patient_id))}</strong></td>
                    <td>${esc(getDoctorName(r.doctor_id))}</td>
                    <td class="wrap">${esc(r.diagnosis)}</td>
                    <td class="wrap">${esc(r.prescription)}</td>
                    <td>${esc(r.follow_up_date || "-")}</td>
                    <td class="actions-cell">
                      ${
                        canEditMedicalRecords()
                          ? `<button class="btn btn-sm btn-outline" data-rec-edit="${r.record_id}">Edit</button>
                             <button class="btn btn-sm btn-danger" data-rec-del="${r.record_id}">Delete</button>`
                          : `<span style="font-size:12px;color:var(--muted);">Read only</span>`
                      }
                    </td>
                  </tr>`
                    )
                    .join("")
                : `<tr><td colspan="8" style="text-align:center;color:var(--muted);">No medical records found.</td></tr>`
            }
          </tbody>
        </table>
      </div>
    </div>
  `;

  const rs = document.getElementById("rec-search");
  rs.oninput = (e) => {
    recordSearch = e.target.value;
    renderMedicalRecordsView();
    const el = document.getElementById("rec-search");
    el.focus();
    el.setSelectionRange(el.value.length, el.value.length);
  };
  const addBtn = document.getElementById("btn-rec-add");
  if (addBtn) addBtn.onclick = () => openMedicalRecordModal();
  document.querySelectorAll("[data-rec-edit]").forEach((b) => { b.onclick = () => openMedicalRecordModal(Number(b.dataset.recEdit)); });
  document.querySelectorAll("[data-rec-del]").forEach((b) => { b.onclick = () => deleteMedicalRecordFlow(Number(b.dataset.recDel)); });
}

function openMedicalRecordModal(recordId = null) {
  const existing = recordId ? db.medical_records.find((r) => r.record_id === recordId) : null;
  openModal(
    existing ? `Edit Medical Record #${existing.record_id}` : "Add Medical Record",
    `<form id="rec-form">
      <div class="form-row">
        <div class="form-group"><label>Patient *</label>
          <select id="rf-pat" ${existing ? "disabled" : ""}>
            ${db.patients.map((p) => `<option value="${p.patient_id}" ${existing?.patient_id === p.patient_id ? "selected" : ""}>${esc(p.patient_code)} - ${esc(p.full_name)}</option>`).join("")}
          </select>
        </div>
        <div class="form-group"><label>Doctor *</label>
          <select id="rf-doc" ${existing ? "disabled" : ""}>
            ${db.doctors.map((d) => `<option value="${d.doctor_id}" ${existing?.doctor_id === d.doctor_id ? "selected" : ""}>${esc(d.full_name)}</option>`).join("")}
          </select>
        </div>
      </div>
      <div class="form-row">
        <div class="form-group"><label>Visit Date *</label><input id="rf-date" type="date" required value="${esc(existing?.visit_date || todayDate())}" /></div>
        <div class="form-group"><label>Follow-Up Date</label><input id="rf-follow" type="date" value="${esc(existing?.follow_up_date || "")}" /></div>
      </div>
      <div class="form-group"><label>Diagnosis *</label><input id="rf-diag" required value="${esc(existing?.diagnosis || "")}" /></div>
      <div class="form-group"><label>Prescription *</label><textarea id="rf-rx" rows="2" required>${esc(existing?.prescription || "")}</textarea></div>
      <div class="form-group"><label>Clinical Notes</label><textarea id="rf-notes" rows="2">${esc(existing?.notes || "")}</textarea></div>
      <div class="modal-actions">
        <button type="button" class="btn btn-outline" id="rf-cancel">Cancel</button>
        <button type="submit" class="btn btn-primary">${existing ? "Save Changes" : "Save Record"}</button>
      </div>
    </form>`,
    (body) => {
      body.querySelector("#rf-cancel").onclick = closeModal;
      body.querySelector("#rec-form").onsubmit = (e) => {
        e.preventDefault();
        const visit_date = body.querySelector("#rf-date").value;
        const follow_up_date = body.querySelector("#rf-follow").value;
        const diagnosis = body.querySelector("#rf-diag").value.trim();
        const prescription = body.querySelector("#rf-rx").value.trim();
        const notes = body.querySelector("#rf-notes").value.trim();

        if (existing) {
          Object.assign(existing, { visit_date, follow_up_date, diagnosis, prescription, notes });
          persistAndLog("UPDATE_MEDREC", `Updated record #${existing.record_id}`);
          toast(`Medical record #${existing.record_id} updated.`, "success");
        } else {
          const patient_id = Number(body.querySelector("#rf-pat").value);
          const doctor_id = Number(body.querySelector("#rf-doc").value);
          const newRec = {
            record_id: nextId(db.medical_records, "record_id"),
            patient_id,
            doctor_id,
            appointment_id: null,
            visit_date,
            diagnosis,
            prescription,
            notes,
            follow_up_date
          };
          db.medical_records.push(newRec);
          persistAndLog("ADD_MEDREC", `Added record #${newRec.record_id} for ${getPatientName(patient_id)}`);
          toast(`Medical record #${newRec.record_id} saved.`, "success");
        }
        closeModal();
        renderApp();
      };
    }
  );
}

function deleteMedicalRecordFlow(recordId) {
  confirmModal(
    "Confirm Delete Medical Record",
    `Delete medical record #${recordId}?`,
    () => {
      db.medical_records = db.medical_records.filter((r) => r.record_id !== recordId);
      persistAndLog("DELETE_MEDREC", `Deleted record #${recordId}`);
      toast(`Medical record #${recordId} deleted.`, "warning");
      renderApp();
    }
  );
}

// ============================================================================
// 6. Reports & Analytics
// ============================================================================
function renderReportsView() {
  const s = computeStats();
  const bloodCounts = {};
  for (const p of db.patients) {
    bloodCounts[p.blood_group] = (bloodCounts[p.blood_group] || 0) + 1;
  }
  const bloodEntries = Object.entries(bloodCounts).sort((a, b) => b[1] - a[1]);
  const maxBlood = Math.max(1, ...bloodEntries.map((x) => x[1]));

  const doctorStats = db.doctors.map((d) => {
    const appts = db.appointments.filter((a) => a.doctor_id === d.doctor_id);
    const completed = appts.filter((a) => a.status === "COMPLETED").length;
    return {
      doctor: d,
      total: appts.length,
      completed,
      revenue: completed * Number(d.consultation_fee)
    };
  });

  document.getElementById("main-content").innerHTML = `
    <div class="kpi-grid">
      <div class="kpi-card"><div class="kpi-label">Total Patients</div><div class="kpi-value">${s.totalPatients}</div></div>
      <div class="kpi-card"><div class="kpi-label">Total Appointments</div><div class="kpi-value">${s.totalAppointments}</div></div>
      <div class="kpi-card"><div class="kpi-label">Completion Rate</div><div class="kpi-value">${s.totalAppointments ? Math.round((s.completedCount / s.totalAppointments) * 100) : 0}%</div></div>
      <div class="kpi-card"><div class="kpi-label">Completed Revenue</div><div class="kpi-value">$${s.completedRevenue.toFixed(2)}</div></div>
    </div>

    <div class="grid-2">
      <div class="panel">
        <div class="panel-header"><div class="panel-title">Blood Group Distribution</div></div>
        <div class="bar-list">
          ${bloodEntries
            .map(
              ([bg, cnt]) => `
            <div>
              <div class="bar-item-head"><span>${esc(bg)}</span><strong>${cnt} patient(s)</strong></div>
              <div class="bar-track"><div class="bar-fill" style="width:${Math.round((cnt / maxBlood) * 100)}%;background:#dc2626;"></div></div>
            </div>`
            )
            .join("")}
        </div>
      </div>

      <div class="panel">
        <div class="panel-header"><div class="panel-title">Department Workload</div></div>
        ${renderDepartmentBars()}
      </div>
    </div>

    <div class="panel">
      <div class="panel-header">
        <div class="panel-title">Doctor Utilization &amp; Revenue Report</div>
        <button class="btn btn-sm btn-outline" id="btn-print-report">Print Report</button>
      </div>
      <div class="table-wrap">
        <table>
          <thead><tr><th>Code</th><th>Doctor</th><th>Department</th><th>Status</th><th>Total Appts</th><th>Completed</th><th>Revenue ($)</th></tr></thead>
          <tbody>
            ${doctorStats
              .map(
                (r) => `
              <tr>
                <td><strong>${esc(r.doctor.doctor_code)}</strong></td>
                <td>${esc(r.doctor.full_name)}</td>
                <td>${esc(getDeptName(r.doctor.department_id))}</td>
                <td>${statusBadge(r.doctor.availability_status)}</td>
                <td>${r.total}</td>
                <td>${r.completed}</td>
                <td>$${r.revenue.toFixed(2)}</td>
              </tr>`
              )
              .join("")}
          </tbody>
        </table>
      </div>
    </div>
  `;

  document.getElementById("btn-print-report").onclick = () => window.print();
}

// ============================================================================
// 7. Activity Stack (LIFO)
// ============================================================================
function renderActivityStackView() {
  const items = activityStack.toArray();
  document.getElementById("main-content").innerHTML = `
    <div class="panel">
      <div class="panel-header">
        <div>
          <div class="panel-title">Activity History Stack (LIFO — Last In, First Out)</div>
          <div style="font-size:12.5px;color:var(--muted);">Top node represents the most recent action pushed onto ActivityStack</div>
        </div>
        <div class="toolbar-group">
          <button class="btn btn-outline" id="btn-stack-peek" ${items.length === 0 ? "disabled" : ""}>Peek Top</button>
          <button class="btn btn-warning" id="btn-stack-pop" ${items.length === 0 ? "disabled" : ""}>Pop Top Entry</button>
        </div>
      </div>
      <div class="stack-list">
        ${
          items.length
            ? items
                .map(
                  (e, i) => `
                <div class="stack-card ${i === 0 ? "top-node" : ""}">
                  <div>
                    ${i === 0 ? `<span class="badge badge-blue" style="margin-right:6px;">TOP</span>` : ""}
                    <strong>${esc(e.action)}</strong>
                    <div style="font-size:12.5px;color:var(--muted);">${esc(e.details)}</div>
                  </div>
                  <div style="text-align:right;font-size:12px;color:var(--muted);">
                    <div><strong>${esc(e.username)}</strong></div>
                    <div>${esc(e.timestamp)}</div>
                  </div>
                </div>`
                )
                .join("")
            : `<p style="color:var(--muted);">Activity stack is empty.</p>`
        }
      </div>
    </div>
  `;

  document.getElementById("btn-stack-peek").onclick = () => {
    const top = activityStack.peek();
    if (top) toast(`TOP: [${top.timestamp}] ${top.action} - ${top.details}`, "info");
  };
  document.getElementById("btn-stack-pop").onclick = () => {
    const popped = activityStack.pop();
    if (popped) {
      db.activity_history = activityStack.toArray();
      saveDatabase(db);
      updateTopPills();
      toast(`Popped: ${popped.action} (${popped.details})`, "warning");
      renderApp();
    }
  };
}

// ============================================================================
// 8. DSA Live Explorer
// ============================================================================
function renderDsaExplorerView() {
  const patients = patientList.toArray();
  const reverseRec = patientList.toArrayReverseRecursive();

  document.getElementById("main-content").innerHTML = `
    <div class="grid-2">
      <div class="panel">
        <div class="panel-header"><div class="panel-title">Search Complexity Lab: Linear O(n) vs Binary O(log n)</div></div>
        <form id="dsa-bench-form" class="toolbar-group" style="margin-bottom:12px;">
          <input id="dsa-target-id" type="number" min="1" placeholder="Patient ID (e.g. 6)" style="width:180px;" required />
          <button type="submit" class="btn btn-primary">Run Search Benchmark</button>
        </form>
        <div id="dsa-bench-output" style="font-size:13.5px;">
          ${
            lastDsaBenchmark ||
            `<p style="color:var(--muted);">Enter a Patient ID to compare Linear Search comparisons against Selection-Sorted Iterative &amp; Recursive Binary Search.</p>`
          }
        </div>
      </div>

      <div class="panel">
        <div class="panel-header"><div class="panel-title">Sort Complexity Lab: Bubble Sort vs Selection Sort</div></div>
        <button class="btn btn-outline" id="btn-run-sort-bench" style="margin-bottom:12px;">Compare Sorts on ${patients.length} Patients</button>
        <div id="dsa-sort-output" style="font-size:13.5px;color:var(--muted);">Click above to measure exact comparison and swap counts.</div>
      </div>
    </div>

    <div class="panel">
      <div class="panel-header"><div class="panel-title">Singly Linked List &amp; Recursive Reverse Traversal</div></div>
      <p style="font-size:13px;color:var(--muted);margin-bottom:10px;">
        <code>countRecursive()</code> = <strong>${patientList.countRecursive()}</strong> &middot;
        Reverse order generated recursively via <code>toArrayReverseRecursive()</code>:
      </p>
      <div class="dsa-chain">
        ${reverseRec
          .map(
            (p, idx) => `
          <div class="dsa-node">
            <strong>${esc(p.patient_code)}</strong> (ID:${p.patient_id})<br/>
            <span>${esc(p.full_name)}</span>
          </div>
          ${idx < reverseRec.length - 1 ? `<span class="dsa-arrow">&rarr;</span>` : ""}`
          )
          .join("")}
      </div>
    </div>
  `;

  document.getElementById("dsa-bench-form").onsubmit = (e) => {
    e.preventDefault();
    const targetId = Number(document.getElementById("dsa-target-id").value);
    const lin = Algorithms.linearSearchById(patients, "patient_id", targetId);
    const sorted = Algorithms.selectionSort(patients, (p) => p.patient_id, true).sorted;
    const binIter = Algorithms.binarySearchById(sorted, "patient_id", targetId);
    const binRec = Algorithms.binarySearchByIdRecursive(sorted, "patient_id", targetId);

    lastDsaBenchmark = `
      <div style="background:var(--surface-alt);border:1px solid var(--border);border-radius:10px;padding:12px;">
        <div><strong>Dataset Size (N):</strong> ${patients.length} patients</div>
        <div><strong>Linear Search (Unsorted):</strong> index=${lin.index}, comparisons=<strong>${lin.comparisons}</strong></div>
        <div><strong>Binary Search (Iterative):</strong> index=${binIter.index}, comparisons=<strong>${binIter.comparisons}</strong></div>
        <div><strong>Binary Search (Recursive):</strong> index=${binRec.index}, comparisons=<strong>${binRec.comparisons}</strong></div>
        <div style="margin-top:8px;">${binIter.item ? `Matched: <strong>${esc(binIter.item.full_name)}</strong> (${esc(binIter.item.patient_code)})` : `<span style="color:var(--danger);">Target ID ${targetId} not found.</span>`}</div>
      </div>
    `;
    persistAndLog("DSA_BENCHMARK", `Compared Linear vs Binary search for Patient ID=${targetId}`);
    renderDsaExplorerView();
  };

  document.getElementById("btn-run-sort-bench").onclick = () => {
    const bubbleAge = Algorithms.bubbleSort(patients, (p) => p.age, true);
    const selectId = Algorithms.selectionSort(patients, (p) => p.patient_id, true);
    document.getElementById("dsa-sort-output").innerHTML = `
      <div style="background:var(--surface-alt);border:1px solid var(--border);border-radius:10px;padding:12px;color:var(--text);">
        <div><strong>Bubble Sort (by Age):</strong> ${bubbleAge.comparisons} comparisons, ${bubbleAge.swaps} swaps</div>
        <div><strong>Selection Sort (by ID):</strong> ${selectId.comparisons} comparisons, ${selectId.swaps} swaps</div>
      </div>
    `;
  };
}

// ============================================================================
// 9. Admin: Departments & Users
// ============================================================================
function renderAdminView() {
  document.getElementById("main-content").innerHTML = `
    <div class="grid-2">
      <div class="panel">
        <div class="panel-header">
          <div class="panel-title">Departments (${db.departments.length})</div>
          <button class="btn btn-sm btn-primary" id="btn-add-dept">+ Add Department</button>
        </div>
        <div class="table-wrap">
          <table>
            <thead><tr><th>ID</th><th>Name</th><th>Location</th><th>Head Doctor</th><th>Ext</th></tr></thead>
            <tbody>
              ${db.departments
                .map(
                  (d) => `<tr><td>${d.department_id}</td><td><strong>${esc(d.name)}</strong></td><td>${esc(d.location)}</td><td>${esc(d.head_doctor_name || "-")}</td><td>${esc(d.phone_ext || "-")}</td></tr>`
                )
                .join("")}
            </tbody>
          </table>
        </div>
      </div>

      <div class="panel">
        <div class="panel-header">
          <div class="panel-title">Staff Users (${db.users.length})</div>
          <button class="btn btn-sm btn-primary" id="btn-add-user">+ Create User</button>
        </div>
        <div class="table-wrap">
          <table>
            <thead><tr><th>ID</th><th>Username</th><th>Full Name</th><th>Role</th><th>Active</th></tr></thead>
            <tbody>
              ${db.users
                .map(
                  (u) => `<tr><td>${u.user_id}</td><td><strong>${esc(u.username)}</strong></td><td>${esc(u.full_name)}</td><td>${statusBadge(u.role)}</td><td>${u.is_active ? "Yes" : "No"}</td></tr>`
                )
                .join("")}
            </tbody>
          </table>
        </div>
      </div>
    </div>
  `;

  document.getElementById("btn-add-dept").onclick = () => {
    openModal(
      "Add New Department",
      `<form id="dept-form">
        <div class="form-group"><label>Department Name *</label><input id="dp-name" required /></div>
        <div class="form-group"><label>Location *</label><input id="dp-loc" required placeholder="Block E - Floor 2" /></div>
        <div class="form-row">
          <div class="form-group"><label>Head Doctor</label><input id="dp-head" /></div>
          <div class="form-group"><label>Phone Ext</label><input id="dp-ext" placeholder="Ext-401" /></div>
        </div>
        <div class="modal-actions">
          <button type="button" class="btn btn-outline" id="dp-cancel">Cancel</button>
          <button type="submit" class="btn btn-primary">Create Department</button>
        </div>
      </form>`,
      (body) => {
        body.querySelector("#dp-cancel").onclick = closeModal;
        body.querySelector("#dept-form").onsubmit = (e) => {
          e.preventDefault();
          const name = body.querySelector("#dp-name").value.trim();
          db.departments.push({
            department_id: nextId(db.departments, "department_id"),
            name,
            location: body.querySelector("#dp-loc").value.trim(),
            head_doctor_name: body.querySelector("#dp-head").value.trim(),
            phone_ext: body.querySelector("#dp-ext").value.trim()
          });
          persistAndLog("ADD_DEPT", `Created department ${name}`);
          toast(`Department ${name} created.`, "success");
          closeModal();
          renderApp();
        };
      }
    );
  };

  document.getElementById("btn-add-user").onclick = () => {
    openModal(
      "Create Staff User",
      `<form id="user-form">
        <div class="form-row">
          <div class="form-group"><label>Username *</label><input id="uf-user" required minlength="3" /></div>
          <div class="form-group"><label>Password *</label><input id="uf-pass" type="password" required minlength="4" /></div>
        </div>
        <div class="form-row">
          <div class="form-group"><label>Full Name *</label><input id="uf-name" required /></div>
          <div class="form-group"><label>Role *</label>
            <select id="uf-role"><option>RECEPTIONIST</option><option>DOCTOR</option><option>ADMIN</option></select>
          </div>
        </div>
        <div id="uf-err" class="form-error hidden"></div>
        <div class="modal-actions">
          <button type="button" class="btn btn-outline" id="uf-cancel">Cancel</button>
          <button type="submit" class="btn btn-primary">Create User</button>
        </div>
      </form>`,
      (body) => {
        body.querySelector("#uf-cancel").onclick = closeModal;
        body.querySelector("#user-form").onsubmit = async (e) => {
          e.preventDefault();
          const username = body.querySelector("#uf-user").value.trim();
          if (db.users.some((u) => u.username.toLowerCase() === username.toLowerCase())) {
            const err = body.querySelector("#uf-err");
            err.textContent = "Username already exists.";
            err.classList.remove("hidden");
            return;
          }
          const password_hash = await sha256Hex(body.querySelector("#uf-pass").value);
          const role = body.querySelector("#uf-role").value;
          db.users.push({
            user_id: nextId(db.users, "user_id"),
            username,
            password_hash,
            full_name: body.querySelector("#uf-name").value.trim(),
            role,
            is_active: true
          });
          persistAndLog("CREATE_USER", `Created staff user ${username} (${role})`);
          toast(`User ${username} created with SHA-256 hash.`, "success");
          closeModal();
          renderApp();
        };
      }
    );
  };
}

// ============================================================================
// 10. Backup & Persistence
// ============================================================================
function downloadTextFile(filename, content, mime = "text/plain") {
  const blob = new Blob([content], { type: mime });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = filename;
  document.body.appendChild(a);
  a.click();
  a.remove();
  URL.revokeObjectURL(url);
}

function renderBackupView() {
  const stamp = new Date().toISOString().replace(/[:.]/g, "-").slice(0, 19);
  document.getElementById("main-content").innerHTML = `
    <div class="grid-2">
      <div class="panel">
        <div class="panel-header"><div class="panel-title">Export Database Backups</div></div>
        <p style="font-size:13.5px;color:var(--muted);margin-bottom:14px;">
          Download your live browser data as CSV, MySQL-compatible <code>.sql</code> (for <code>hospital_management_db</code>), or full JSON snapshot.
        </p>
        <div class="toolbar-group">
          <button class="btn btn-primary" id="btn-exp-csv">Download CSV Backup</button>
          <button class="btn btn-success" id="btn-exp-sql">Download MySQL (.sql)</button>
          <button class="btn btn-outline" id="btn-exp-json">Download JSON</button>
        </div>
      </div>

      <div class="panel">
        <div class="panel-header"><div class="panel-title">Restore &amp; Reset</div></div>
        <p style="font-size:13.5px;color:var(--muted);margin-bottom:14px;">
          Restore a previously exported <code>.json</code> backup file or reset the browser database back to the synthetic hospital seed data.
        </p>
        <div class="toolbar-group">
          <input type="file" id="inp-import-json" accept=".json" style="width:auto;" />
          <button class="btn btn-danger" id="btn-reset-db">Reset to Sample Data</button>
        </div>
      </div>
    </div>
  `;

  document.getElementById("btn-exp-csv").onclick = () => {
    downloadTextFile(`hms_backup_${stamp}.csv`, exportDatabaseAsCsv(db), "text/csv");
    persistAndLog("BACKUP_CSV", `Exported hms_backup_${stamp}.csv`);
    toast("CSV backup downloaded.", "success");
  };
  document.getElementById("btn-exp-sql").onclick = () => {
    downloadTextFile(`hms_backup_${stamp}.sql`, exportDatabaseAsSql(db), "application/sql");
    persistAndLog("BACKUP_SQL", `Exported hms_backup_${stamp}.sql`);
    toast("MySQL .sql backup downloaded.", "success");
  };
  document.getElementById("btn-exp-json").onclick = () => {
    downloadTextFile(`hms_backup_${stamp}.json`, JSON.stringify(db, null, 2), "application/json");
    persistAndLog("BACKUP_JSON", `Exported hms_backup_${stamp}.json`);
    toast("JSON snapshot downloaded.", "success");
  };
  document.getElementById("inp-import-json").onchange = async (e) => {
    const file = e.target.files[0];
    if (!file) return;
    try {
      const parsed = JSON.parse(await file.text());
      if (!Array.isArray(parsed.patients) || !Array.isArray(parsed.doctors)) {
        throw new Error("Invalid HMS JSON backup structure.");
      }
      db = parsed;
      persistAndLog("RESTORE_JSON", `Restored backup from ${file.name}`);
      toast("Database restored from JSON backup.", "success");
      renderApp();
    } catch (err) {
      toast(err.message || "Failed to parse JSON backup.", "error");
    }
  };
  document.getElementById("btn-reset-db").onclick = () => {
    confirmModal(
      "Reset Database to Seed Data",
      "This overwrites all browser-saved changes with the original synthetic hospital_management_db dataset.",
      () => {
        db = resetDatabase();
        syncDSAFromDB();
        toast("Database reset to synthetic sample data.", "warning");
        renderApp();
      },
      "Reset Data"
    );
  };
}

// ============================================================================
// Main Render Router
// ============================================================================
const TAB_META = {
  dashboard: ["Dashboard", "Live clinical KPIs, waiting queue & analytics"],
  patients: ["Patient Management", "Singly Linked List + Bubble/Selection Sort + Binary Search"],
  doctors: ["Doctor Management", "Specializations, availability & Selection Sort by fee"],
  appointments: ["Appointment Scheduling", "Book, reschedule, complete & cancel appointments"],
  queue: ["Patient Waiting Queue (FIFO)", "First-In First-Out consultation queue management"],
  records: ["Medical Records", "Diagnoses, prescriptions, clinical notes & follow-ups"],
  reports: ["Reports & Analytics", "Department workload, blood groups & revenue metrics"],
  activity: ["Activity History (LIFO Stack)", "Real-time session audit stack"],
  dsa: ["DSA Live Explorer", "Interactive complexity benchmarks & recursive traversal"],
  admin: ["Departments & Users", "Hospital structure & SHA-256 staff accounts"],
  backup: ["Backups & Data Persistence", "Export CSV / MySQL .sql / JSON & restore"]
};

function renderApp() {
  if (!currentUser) return;
  syncDSAFromDB();
  renderSidebar();

  const [title, sub] = TAB_META[activeTab] || TAB_META.dashboard;
  document.getElementById("page-title").textContent = title;
  document.getElementById("page-subtitle").textContent = sub;

  switch (activeTab) {
    case "dashboard": renderDashboard(); break;
    case "patients": renderPatientsView(); break;
    case "doctors": renderDoctorsView(); break;
    case "appointments": renderAppointmentsView(); break;
    case "queue": renderWaitingQueueView(); break;
    case "records": renderMedicalRecordsView(); break;
    case "reports": renderReportsView(); break;
    case "activity": renderActivityStackView(); break;
    case "dsa": renderDsaExplorerView(); break;
    case "admin": renderAdminView(); break;
    case "backup": renderBackupView(); break;
    default: renderDashboard();
  }
}

// ============================================================================
// Auth & Bootstrap
// ============================================================================
async function signIn(username, password) {
  const hash = await sha256Hex(password);
  const found = db.users.find(
    (u) => u.username.toLowerCase() === username.trim().toLowerCase() && u.password_hash === hash && u.is_active
  );
  if (!found) return false;

  currentUser = found;
  activeTab = "dashboard";
  document.getElementById("login-screen").classList.add("hidden");
  document.getElementById("app-shell").classList.remove("hidden");

  const initials = found.full_name
    .split(" ")
    .map((w) => w[0])
    .join("")
    .slice(0, 2)
    .toUpperCase();
  document.getElementById("user-avatar").textContent = initials;
  document.getElementById("user-fullname").textContent = found.full_name;
  document.getElementById("user-role-badge").textContent = found.role;

  syncDSAFromDB();
  persistAndLog("LOGIN", `Signed in as ${found.role}`);
  renderApp();
  toast(`Welcome, ${found.full_name} (${found.role})`, "success");
  return true;
}

function init() {
  syncDSAFromDB();

  document.getElementById("login-form").onsubmit = async (e) => {
    e.preventDefault();
    const u = document.getElementById("login-username").value;
    const p = document.getElementById("login-password").value;
    const errEl = document.getElementById("login-error");
    errEl.classList.add("hidden");
    const ok = await signIn(u, p);
    if (!ok) {
      errEl.textContent = "Invalid username or password.";
      errEl.classList.remove("hidden");
    }
  };

  document.querySelectorAll(".demo-chip").forEach((chip) => {
    chip.onclick = async () => {
      document.getElementById("login-username").value = chip.dataset.user;
      document.getElementById("login-password").value = chip.dataset.pass;
      await signIn(chip.dataset.user, chip.dataset.pass);
    };
  });

  document.getElementById("btn-logout").onclick = () => {
    persistAndLog("LOGOUT", "User signed out");
    currentUser = null;
    document.getElementById("app-shell").classList.add("hidden");
    document.getElementById("login-screen").classList.remove("hidden");
    document.getElementById("login-password").value = "";
  };

  document.getElementById("btn-menu-toggle").onclick = () => {
    document.getElementById("sidebar").classList.toggle("open");
    document.getElementById("sidebar-backdrop").classList.toggle("hidden");
  };
  document.getElementById("sidebar-backdrop").onclick = closeMobileSidebar;
  document.getElementById("modal-close").onclick = closeModal;
  document.getElementById("modal-overlay").onclick = (e) => {
    if (e.target.id === "modal-overlay") closeModal();
  };
}

init();
