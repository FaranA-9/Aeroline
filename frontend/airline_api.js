// -----------------------------------------------------------------------------
// FRONTEND / C++ CONNECTION
// React sends requests through this one file. All actual flight searching,
// Dijkstra, DFS, sorted schedules and reservation changes happen in C++.
// WASI is a small compatibility layer that lets compiled C++ run in a browser.
// -----------------------------------------------------------------------------
import { WASI, OpenFile, File, ConsoleStdout } from "@bjorn3/browser_wasi_shim";

let wasm; // The loaded C++ WebAssembly instance.
export let cities = [];
export let flights = [];
export let canStore = true; // False if browser blocks local storage.

// Keep the same storage key as earlier versions so existing bookings still restore.
const storageKey = "aeroline-reservations-v2";
const encoder = new TextEncoder();
const decoder = new TextDecoder();

// Only GUI metadata lives here; actual city names and timetable come from C++.
const cityInfo = {
  Lahore: ["LHE", "Punjab"],
  Karachi: ["KHI", "Sindh"],
  Islamabad: ["ISB", "Federal Capital"],
  Peshawar: ["PEW", "Khyber Pakhtunkhwa"],
  Quetta: ["UET", "Balochistan"],
  Multan: ["MUX", "Punjab"],
  Skardu: ["KDU", "Gilgit-Baltistan"],
  Gilgit: ["GIL", "Gilgit-Baltistan"],
};

// Operation numbers must match the switch cases in backend/webassembly_bridge.cpp.
const OP = {
  INIT: 0,
  CITIES: 1,
  FLIGHTS: 2,
  ROUTE: 3,
  SHORTEST: 4,
  SCHEDULE: 5,
  REACHABLE: 6,
  RESERVATIONS: 7,
  BOOK: 8,
  DELETE: 9,
  PASSENGERS: 10,
};

// Writes a JS string into one of the two C++ text buffers.
// A null byte terminates every C-style string.
function writeString(which, text) {
  const bytes = encoder.encode(String(text || ""));
  if (bytes.length >= 512) throw new Error("Input is too long.");
  // WebAssembly shares a linear byte buffer with JS; pointer is an offset into it.
  const pointer = wasm.exports.web_input(which);
  const memory = new Uint8Array(wasm.exports.memory.buffer);
  memory.set(bytes, pointer);
  memory[pointer + bytes.length] = 0;
}

// Call C++, copy the returned null-terminated JSON string, then parse it.
// This is synchronous once WASM finishes loading, so React can use it directly.
function call(op, first = "", second = "", ...numbers) {
  if (!wasm) throw new Error("Airline backend is not loaded.");
  writeString(1, first);
  writeString(2, second);
  // All web_call requests have exactly 8 integer parameters after the operation.
  // The C++ command accepts eight integer slots even when a command uses fewer.
  const args = [...numbers];
  while (args.length < 8) args.push(0);
  // The exported function returns the offset of its JSON string in WASM memory.
  const pointer = wasm.exports.web_call(op, ...args);
  const memory = new Uint8Array(wasm.exports.memory.buffer);
  let end = pointer;
  while (memory[end] !== 0 && end < memory.length) end++;
  return JSON.parse(decoder.decode(memory.subarray(pointer, end)));
}

// Load the compiled backend before the React interface is displayed.
// Optional bytes are useful for the Node.js tests; the browser fetches the file.
export async function initBackend(bytes) {
  if (!bytes) {
    const response = await fetch("/airline.wasm");
    if (!response.ok) throw new Error("Could not load the C++ backend.");
    bytes = await response.arrayBuffer();
  }
  // Give the C++ runtime simple stdin/stdout/stderr file descriptors in the browser.
  const wasi = new WASI(
    [],
    [],
    [
      new OpenFile(new File([])),
      ConsoleStdout.lineBuffered((message) => console.log(message)),
      ConsoleStdout.lineBuffered((message) => console.error(message)),
    ],
  );
  const { instance } = await WebAssembly.instantiate(bytes, {
    wasi_snapshot_preview1: wasi.wasiImport,
  });
  wasi.initialize(instance); // Runs C++ global constructors.
  wasm = instance;
  // C++ builds all flight nodes and clears its passenger list.
  call(OP.INIT);
  const names = call(OP.CITIES);
  // Keep the original GUI order, then display any city added to the C++ data.
  const order = [
    ...Object.keys(cityInfo).filter((name) => names.includes(name)),
    ...names.filter((name) => !cityInfo[name]),
  ];
  // Add presentation metadata to each real city name; this is not another timetable.
  cities = order.map((name) => ({
    name,
    code: cityInfo[name]?.[0] || name.slice(0, 3).toUpperCase(),
    region: cityInfo[name]?.[1] || "Pakistan",
  }));
  flights = call(OP.FLIGHTS);
  canStore = true;
  restoreReservations();
}

// Presentation helpers only; the algorithmic calculations are C++ functions.
export const city = (name) =>
  cities.find((c) => c.name === name) || { name, code: "—" };
export const time = (minutes) =>
  String(Math.floor(minutes / 60)).padStart(2, "0") +
  ":" +
  String(minutes % 60).padStart(2, "0");
export function duration(minutes) {
  const hours = Math.floor(minutes / 60),
    rest = minutes % 60;
  return (
    [hours ? hours + "h" : "", rest ? rest + "m" : ""]
      .filter(Boolean)
      .join(" ") || "0m"
  );
}

// All read operations go directly to the shared C++ database.
export const findRoute = (from, to) => call(OP.ROUTE, from, to);
export const shortestPath = (from, to) => call(OP.SHORTEST, from, to);
export const schedule = (name, mode) =>
  call(OP.SCHEDULE, name, "", mode === "arrivals" ? 1 : 0);
export const reachable = (name) => call(OP.REACHABLE, name);
export const getReservations = () => call(OP.RESERVATIONS);
export const getPassengers = (flightNo) =>
  call(OP.PASSENGERS, "", "", Number(flightNo));

// HTML date strings are YYYY-MM-DD; C++ expects YYYYMMDD as an integer.
function numericDate(date) {
  return date ? Number(date.replaceAll("-", "")) : 0;
}

// Strip the human-readable AL- prefix before passing the numeric ID to C++.
function numericId(id) {
  return Number(String(id).replace("AL-", "")) || 0;
}

// Translate the GUI's selected flight objects into the exact flight numbers
// expected by CreateSelectedReservation in C++. C++ validates the booking.
function insert(reservation, restoreId = 0) {
  const { first, last, trip, date, returnDate, legs, returnLegs } = reservation;
  return call(
    OP.BOOK,
    first,
    last,
    trip === "roundtrip" ? 0 : 1,
    numericDate(date),
    numericDate(returnDate),
    legs?.[0]?.no || 0,
    legs?.[1]?.no || 0,
    returnLegs?.[0]?.no || 0,
    returnLegs?.[1]?.no || 0,
    restoreId,
  );
}

// Persistence is not a second database implementation. The browser saves
// a snapshot of C++ reservation results, then C++ rebuilds its linked list and
// passenger counts on reload. Reservations remain specific to each browser.
function persistReservations() {
  try {
    localStorage.setItem(storageKey, JSON.stringify(getReservations()));
  } catch {
    canStore = false;
  }
}

// Rebuild the linked list from saved JSON instead of relying on raw pointers
// surviving a page reload (they cannot).
function restoreReservations() {
  try {
    const stored = JSON.parse(localStorage.getItem(storageKey) || "[]");
    if (Array.isArray(stored)) {
      for (const reservation of stored) {
        // Revalidate every stored route and preserve the reference.
        try {
          insert(reservation, numericId(reservation.id));
        } catch {
          /* invalid record */
        }
      }
    }
  } catch {
    canStore = false;
  }
  flights = call(OP.FLIGHTS); // Re-read C++ passenger counts.
}

export function saveReservation(reservation) {
  const created = insert(reservation);
  if (!created)
    throw new Error(
      "The C++ backend rejected this reservation. Check the selected route and dates.",
    );
  // Counts may have changed; fetch the new records, then save a fresh snapshot.
  flights = call(OP.FLIGHTS);
  persistReservations();
  return created;
}

export function deleteReservation(id) {
  if (!call(OP.DELETE, "", "", numericId(id)))
    throw new Error("Reservation not found.");
  flights = call(OP.FLIGHTS);
  persistReservations();
}
