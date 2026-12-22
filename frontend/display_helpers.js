import * as api from "./airline_api.js";

// Cards show the airport code while searches use the full city name.
export const cityLabel = (name) => api.city(name).code;

// Use local calendar fields rather than UTC, so today matches the user's timezone.
export const today = () => {
  const d = new Date();
  // Months start at zero in JavaScript. Date inputs need two digits for month and day.
  return `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, "0")}-${String(d.getDate()).padStart(2, "0")}`;
};

// Subtract the first departure from the final arrival to include time between flights.
export const elapsed = (legs) => api.duration(legs.at(-1).arr - legs[0].dep);
