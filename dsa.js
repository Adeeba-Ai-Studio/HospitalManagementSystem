/**
 * Native Data Structures & Algorithms (DSA) Module for Hospital Management System
 * Mirrors the C++17 DSA architecture in JavaScript:
 *  - Singly Linked List (PatientLinkedList)
 *  - FIFO Queue (AppointmentQueue)
 *  - LIFO Stack (ActivityStack)
 *  - Linear Search, Binary Search (Iterative & Recursive)
 *  - Bubble Sort, Selection Sort, and Recursion helpers
 */

class PatientNode {
  constructor(data) {
    this.data = data;
    this.next = null;
  }
}

export class PatientLinkedList {
  constructor() {
    this.head = null;
    this.tail = null;
    this.count = 0;
  }

  clear() {
    this.head = null;
    this.tail = null;
    this.count = 0;
  }

  insertFront(patient) {
    const node = new PatientNode({ ...patient });
    node.next = this.head;
    this.head = node;
    if (!this.tail) this.tail = node;
    this.count++;
  }

  insertBack(patient) {
    const node = new PatientNode({ ...patient });
    if (!this.tail) {
      this.head = this.tail = node;
    } else {
      this.tail.next = node;
      this.tail = node;
    }
    this.count++;
  }

  updateById(updated) {
    let curr = this.head;
    while (curr) {
      if (curr.data.patient_id === updated.patient_id) {
        curr.data = { ...updated };
        return true;
      }
      curr = curr.next;
    }
    return false;
  }

  deleteById(patientId) {
    let curr = this.head;
    let prev = null;
    while (curr) {
      if (curr.data.patient_id === patientId) {
        if (!prev) {
          this.head = curr.next;
        } else {
          prev.next = curr.next;
        }
        if (curr === this.tail) {
          this.tail = prev;
        }
        this.count--;
        return true;
      }
      prev = curr;
      curr = curr.next;
    }
    return false;
  }

  searchById(patientId) {
    let curr = this.head;
    let steps = 0;
    while (curr) {
      steps++;
      if (curr.data.patient_id === patientId) {
        return { patient: curr.data, comparisons: steps };
      }
      curr = curr.next;
    }
    return { patient: null, comparisons: steps };
  }

  searchByKeywordLinear(keyword) {
    const q = (keyword || "").trim().toLowerCase();
    const matches = [];
    let comparisons = 0;
    let curr = this.head;
    while (curr) {
      comparisons++;
      const p = curr.data;
      if (
        !q ||
        p.full_name.toLowerCase().includes(q) ||
        p.patient_code.toLowerCase().includes(q) ||
        p.phone.toLowerCase().includes(q) ||
        p.blood_group.toLowerCase().includes(q)
      ) {
        matches.push(p);
      }
      curr = curr.next;
    }
    return { matches, comparisons };
  }

  // Recursive node counting
  countRecursive(node = this.head) {
    if (!node) return 0;
    return 1 + this.countRecursive(node.next);
  }

  // Recursive reverse traversal
  toArrayReverseRecursive(node = this.head, out = []) {
    if (!node) return out;
    this.toArrayReverseRecursive(node.next, out);
    out.push(node.data);
    return out;
  }

  toArray() {
    const out = [];
    let curr = this.head;
    while (curr) {
      out.push({ ...curr.data });
      curr = curr.next;
    }
    return out;
  }
}

class QueueNode {
  constructor(data) {
    this.data = data;
    this.next = null;
  }
}

export class AppointmentQueue {
  constructor() {
    this.front = null;
    this.rear = null;
    this.count = 0;
  }

  clear() {
    this.front = null;
    this.rear = null;
    this.count = 0;
  }

  enqueue(appointment) {
    const node = new QueueNode({ ...appointment });
    if (!this.rear) {
      this.front = this.rear = node;
    } else {
      this.rear.next = node;
      this.rear = node;
    }
    this.count++;
  }

  dequeue() {
    if (!this.front) return null;
    const item = this.front.data;
    this.front = this.front.next;
    if (!this.front) this.rear = null;
    this.count--;
    return item;
  }

  peek() {
    return this.front ? { ...this.front.data } : null;
  }

  removeById(appointmentId) {
    let curr = this.front;
    let prev = null;
    while (curr) {
      if (curr.data.appointment_id === appointmentId) {
        if (!prev) {
          this.front = curr.next;
        } else {
          prev.next = curr.next;
        }
        if (curr === this.rear) {
          this.rear = prev;
        }
        this.count--;
        return true;
      }
      prev = curr;
      curr = curr.next;
    }
    return false;
  }

  size() {
    return this.count;
  }

  toArray() {
    const out = [];
    let curr = this.front;
    while (curr) {
      out.push({ ...curr.data });
      curr = curr.next;
    }
    return out;
  }
}

class StackNode {
  constructor(data) {
    this.data = data;
    this.next = null;
  }
}

export class ActivityStack {
  constructor(maxItems = 200) {
    this.top = null;
    this.count = 0;
    this.maxItems = maxItems;
  }

  clear() {
    this.top = null;
    this.count = 0;
  }

  push(entry) {
    const node = new StackNode({ ...entry });
    node.next = this.top;
    this.top = node;
    this.count++;

    // Keep bounded history without losing LIFO semantics
    if (this.count > this.maxItems) {
      let curr = this.top;
      for (let i = 1; i < this.maxItems && curr; i++) {
        curr = curr.next;
      }
      if (curr) {
        curr.next = null;
        this.count = this.maxItems;
      }
    }
  }

  pop() {
    if (!this.top) return null;
    const item = this.top.data;
    this.top = this.top.next;
    this.count--;
    return item;
  }

  peek() {
    return this.top ? { ...this.top.data } : null;
  }

  size() {
    return this.count;
  }

  toArray() {
    const out = [];
    let curr = this.top;
    while (curr) {
      out.push({ ...curr.data });
      curr = curr.next;
    }
    return out;
  }

  loadFromArrayOldestFirst(entries) {
    this.clear();
    // Expect entries stored newest-first; push from oldest to newest so top matches
    for (let i = entries.length - 1; i >= 0; i--) {
      this.push(entries[i]);
    }
  }
}

export const Algorithms = {
  linearSearchById(arr, idKey, targetId) {
    let comparisons = 0;
    for (let i = 0; i < arr.length; i++) {
      comparisons++;
      if (arr[i][idKey] === targetId) {
        return { index: i, item: arr[i], comparisons };
      }
    }
    return { index: -1, item: null, comparisons };
  },

  bubbleSort(arr, getValue, ascending = true) {
    const copy = arr.map((x) => ({ ...x }));
    let comparisons = 0;
    let swaps = 0;
    const n = copy.length;
    for (let i = 0; i < n - 1; i++) {
      let swapped = false;
      for (let j = 0; j < n - i - 1; j++) {
        comparisons++;
        const a = getValue(copy[j]);
        const b = getValue(copy[j + 1]);
        const shouldSwap = ascending ? a > b : a < b;
        if (shouldSwap) {
          const tmp = copy[j];
          copy[j] = copy[j + 1];
          copy[j + 1] = tmp;
          swaps++;
          swapped = true;
        }
      }
      if (!swapped) break;
    }
    return { sorted: copy, comparisons, swaps };
  },

  selectionSort(arr, getValue, ascending = true) {
    const copy = arr.map((x) => ({ ...x }));
    let comparisons = 0;
    let swaps = 0;
    const n = copy.length;
    for (let i = 0; i < n - 1; i++) {
      let bestIdx = i;
      for (let j = i + 1; j < n; j++) {
        comparisons++;
        const cand = getValue(copy[j]);
        const best = getValue(copy[bestIdx]);
        const isBetter = ascending ? cand < best : cand > best;
        if (isBetter) bestIdx = j;
      }
      if (bestIdx !== i) {
        const tmp = copy[i];
        copy[i] = copy[bestIdx];
        copy[bestIdx] = tmp;
        swaps++;
      }
    }
    return { sorted: copy, comparisons, swaps };
  },

  binarySearchById(sortedArr, idKey, targetId) {
    let low = 0;
    let high = sortedArr.length - 1;
    let comparisons = 0;
    while (low <= high) {
      const mid = Math.floor(low + (high - low) / 2);
      comparisons++;
      const midVal = sortedArr[mid][idKey];
      if (midVal === targetId) {
        return { index: mid, item: sortedArr[mid], comparisons };
      }
      if (midVal < targetId) low = mid + 1;
      else high = mid - 1;
    }
    return { index: -1, item: null, comparisons };
  },

  binarySearchByIdRecursive(sortedArr, idKey, targetId, low = 0, high = sortedArr.length - 1, comparisons = 0) {
    if (low > high) return { index: -1, item: null, comparisons };
    const mid = Math.floor(low + (high - low) / 2);
    comparisons++;
    const midVal = sortedArr[mid][idKey];
    if (midVal === targetId) {
      return { index: mid, item: sortedArr[mid], comparisons };
    }
    if (midVal < targetId) {
      return this.binarySearchByIdRecursive(sortedArr, idKey, targetId, mid + 1, high, comparisons);
    }
    return this.binarySearchByIdRecursive(sortedArr, idKey, targetId, low, mid - 1, comparisons);
  },

  sumDoctorFeesRecursive(doctors, index = 0) {
    if (index >= doctors.length) return 0;
    return Number(doctors[index].consultation_fee) + this.sumDoctorFeesRecursive(doctors, index + 1);
  }
};
