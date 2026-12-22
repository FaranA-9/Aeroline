// Translate React requests into C++ operations and decode the JSON replies.
// WASI supplies the runtime services the compiled program needs in a browser.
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

// Encode text as UTF-8 before copying it into the selected C++ input buffer.
// A null byte terminates every C-style string.
function writeString(which, text) {
  const bytes = encoder.encode(String(text || ""));
  // Reserve one of the 512 bytes for the terminating zero.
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
  // The bridge uses the same argument layout for every operation.
  // Pad unused numeric slots with zeros to match the C++ signature.
  const args = [...numbers];
  while (args.length < 8) args.push(0);
  // The exported function returns the offset of its JSON string in WASM memory.
  const pointer = wasm.exports.web_call(op, ...args);
  // Read memory again in case the C++ call grew the WebAssembly buffer.
  const memory = new Uint8Array(wasm.exports.memory.buffer);
  // Stop at the first zero byte so only this response gets decoded.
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
  // Connect the compiled module to the browser's WASI implementation.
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

// Keep unknown city names readable even when no airport code is available.
export const city = (name) =>
  cities.find((c) => c.name === name) || { name, code: "—" };

// Split minutes since midnight into a zero-padded 24-hour clock time.
export const time = (minutes) =>
  String(Math.floor(minutes / 60)).padStart(2, "0") +
  ":" +
  String(minutes % 60).padStart(2, "0");

// Omit empty units but give a zero-length interval an explicit label.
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

// The bridge uses 1 for arrivals and 0 for departures.
export const schedule = (name, mode) =>
  call(OP.SCHEDULE, name, "", mode === "arrivals" ? 1 : 0);
export const reachable = (name) => call(OP.REACHABLE, name);
export const getReservations = () => call(OP.RESERVATIONS);

// Browser select values are strings, so convert the flight number before calling C++.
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
    // Each direction has two flight slots. Zero marks an unused slot.
    legs?.[0]?.no || 0,
    legs?.[1]?.no || 0,
    returnLegs?.[0]?.no || 0,
    returnLegs?.[1]?.no || 0,
    restoreId,
  );
}

// Save a browser-local snapshot so C++ can rebuild bookings after a reload.
function persistReservations() {
  try {
    localStorage.setItem(storageKey, JSON.stringify(getReservations()));
  } catch {
    // A storage failure leaves the current in-memory bookings available.
    canStore = false;
  }
}

// Browser storage holds plain records. Reinsert them to rebuild the C++ list.
// Handle each booking separately so one bad record cannot block the rest.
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

// Only update the saved snapshot after C++ accepts the booking.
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

// Remove the record in C++ first, then refresh counts and browser storage.
export function deleteReservation(id) {
  if (!call(OP.DELETE, "", "", numericId(id)))
    throw new Error("Reservation not found.");
  flights = call(OP.FLIGHTS);
  persistReservations();
}
