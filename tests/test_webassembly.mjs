// Test the REAL compiled C++ backend through the same JS calls React uses.
// A tiny localStorage mock makes the test run without a browser.
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import * as api from "../frontend/airline_api.js";

// A fake browser storage object keeps tests deterministic outside a browser.
let storage = {};
globalThis.localStorage = {
  getItem: key => storage[key] ?? null,
  setItem: (key, value) => { storage[key] = value; },
};
const bytes = await readFile(new URL("../public/airline.wasm", import.meta.url));
await api.initBackend(bytes);

// Validate the original dataset, list ordering and route algorithms.
assert.equal(api.cities.length, 8);
assert.equal(api.flights.length, 19);
assert.equal(api.schedule("Lahore", "departures")[0].no, 111);
assert.equal(api.schedule("Karachi", "arrivals")[0].no, 111);
assert.equal(api.reachable("Lahore").length, 7);
assert.equal(api.findRoute("Lahore", "Karachi")[0][0].no, 111);
assert.deepEqual(api.findRoute("Quetta", "Peshawar")[0].map(f => f.no), [901, 604]);
assert.deepEqual(api.findRoute("Lahore", "Skardu"), []);
assert.deepEqual(api.shortestPath("Lahore", "Karachi")[0].map(f => f.no), [111]);

// Use the same API as the reservation form, and verify shared flight counts.
const trip = api.findRoute("Lahore", "Karachi")[0];
const back = api.findRoute("Karachi", "Lahore")[0];
const z = api.saveReservation({first:"Zain",last:"Khan",trip:"oneway",date:"2026-12-25",legs:trip});
const a = api.saveReservation({first:"Ali",last:"Ahmed",trip:"roundtrip",date:"2026-12-25",returnDate:"2026-12-26",legs:trip,returnLegs:back});
assert.deepEqual(api.getPassengers(111).map(p => p.last), ["Ahmed", "Khan"]);
assert.equal(api.flights.find(f => f.no === 111).passengers, 2);
assert.equal(api.flights.find(f => f.no === 602).passengers, 1);
// Invalid same-day returns and impossible calendar dates must be rejected.
assert.throws(() => api.saveReservation({first:"X",last:"Y",trip:"roundtrip",date:"2026-12-25",returnDate:"2026-12-25",legs:trip,returnLegs:back}));
assert.throws(() => api.saveReservation({first:"X",last:"Y",trip:"oneway",date:"2026-02-30",legs:trip}));

// Reload: restore C++ linked list (and preserve IDs/counts) from the snapshot.
await api.initBackend(bytes);
assert.deepEqual(api.getReservations().map(p => p.id), [a.id, z.id]);
assert.equal(api.flights.find(f => f.no === 111).passengers, 2);
// Remove both records and verify all booked leg counts return to zero.
api.deleteReservation(z.id);
api.deleteReservation(a.id);
assert.equal(api.getReservations().length, 0);
assert.equal(api.flights.find(f => f.no === 111).passengers, 0);
assert.equal(api.flights.find(f => f.no === 602).passengers, 0);
console.log("All WebAssembly integration tests passed.");
