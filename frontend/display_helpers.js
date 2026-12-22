import * as api from "./airline_api.js";

// Small formatting helpers; the C++ backend supplies the real city and flight data.
export const cityLabel = (name) => api.city(name).code;
// Use local calendar fields rather than UTC, so today matches the user's timezone.
export const today = () => {
  const d = new Date();
  return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, "0")}-${String(d.getDate()).padStart(2, "0")}`;
};

// Time values from C++ are minutes since midnight; includes any layover.
export const elapsed = (legs) => api.duration(legs.at(-1).arr - legs[0].dep);
