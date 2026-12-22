import React from "react";
import * as api from "../airline_api.js";
import { I } from "./Icon.jsx";
import { cityLabel, elapsed } from "../display_helpers.js";

// The parent owns the city value so a swap updates both fields together.
export function CitySelect({ label, value, onChange }) {
  return (
    <label className="city-field">
      <span className="field-label">{label}</span>
      <div className="city-value">
        <span>{cityLabel(value)}</span>
        <I name="chevron" size={16} />
      </div>
      <span className="city-name">{value}, Pakistan</span>
      {/* Native select overlays the styled city field; parent receives the new value. */}
      <select
        value={value}
        onChange={(e) => onChange(e.target.value)}
        aria-label={label}
      >
        {/* Render one option per city supplied by the C++ database. */}
        {api.cities.map((c) => (
          <option key={c.name} value={c.name}>
            {c.name} ({c.code})
          </option>
        ))}
      </select>
    </label>
  );
}
// Flight result card: departure/arrival, connection timeline and (when
// applicable) a booking button. The route has already been found in C++.
export function RouteCard({ legs, book, onBook, shortest }) {
  // The outer endpoints summarize the trip even when it has several flights.
  const first = legs[0],
    last = legs.at(-1);
  return (
    <article className="route-card">
      <div className="route-card-head">
        <div className="flight-brand">
          <span className="mini-logo">
            <I name="plane" size={16} />
          </span>
          <div>
            <b>Aeroline</b>
            <small>{legs.map((l) => "AL " + l.no).join(" · ")}</small>
          </div>
        </div>
        {/* The badge distinguishes shortest paths from ordinary route results. */}
        <span className={"tag " + (shortest ? "best" : "")}>
          {shortest
            ? "Shortest journey"
            : legs.length === 1
              ? "Nonstop"
              : legs.length - 1 + " connection" + (legs.length > 2 ? "s" : "")}
        </span>
      </div>
      {/* The route timeline uses the first departure and final arrival, not just one leg. */}
      <div className="route-main">
        <div className="airport">
          <strong>{api.time(first.dep)}</strong>
          <span>{cityLabel(first.from)}</span>
          <small>{first.from}</small>
        </div>
        <div className="route-visual">
          <span className="duration">
            <I name="clock" size={14} />
            {elapsed(legs)}
          </span>
          <div className="line">
            <span></span>
            {/* Each leg after the first starts at a connecting city. */}
            {legs.slice(1).map((l, i) => (
              <span key={i} className="stop-dot" title={l.from}></span>
            ))}
            <I name="plane" size={20} />
          </div>
          <small>
            {legs.length === 1
              ? "Direct flight"
              : legs
                  .slice(1)
                  .map((l) => l.from)
                  .join(" · ")}
          </small>
        </div>
        <div className="airport last">
          <strong>{api.time(last.arr)}</strong>
          <span>{cityLabel(last.to)}</span>
          <small>{last.to}</small>
        </div>
      </div>
      {/* Conditional rendering: show individual legs only for connecting flights. */}
      {legs.length > 1 && (
        <div className="leg-list">
          {legs.map((l, i) => (
            <React.Fragment key={l.no}>
              <div>
                <span>
                  AL {l.no} · {l.from} to {l.to}
                </span>
                <b>
                  {api.time(l.dep)} – {api.time(l.arr)}
                </b>
              </div>
              {/* Layover time runs from this arrival to the next departure. */}
              {i < legs.length - 1 && (
                <small>
                  {api.duration(legs[i + 1].dep - l.arr)} layover in {l.to}
                </small>
              )}
            </React.Fragment>
          ))}
        </div>
      )}
      {/* Start with the origin and append each destination in travel order. */}
      {shortest && (
        <div className="path-list">
          {[first.from, ...legs.map((l) => l.to)].map((c, i) => (
            <React.Fragment key={i}>
              {i > 0 && <I name="arrow" size={14} />}
              <span>{c}</span>
            </React.Fragment>
          ))}
        </div>
      )}
      {/* Pass every leg to the dialog so a connection stays in one booking. */}
      {book && (
        <div className="route-card-foot">
          <span>Daily timetable</span>
          <button className="btn outline" onClick={() => onBook(legs)}>
            Select flight
          </button>
        </div>
      )}
    </article>
  );
}
// Shared table for sorted departures, arrivals, and all flights.
export function FlightTable({ flights }) {
  return (
    <div className="table-wrap">
      <table>
        <thead>
          <tr>
            <th>Flight</th>
            <th>Departure</th>
            <th>Arrival</th>
            <th>Duration</th>
          </tr>
        </thead>
        <tbody>
          {/* map creates a row for each flight. The unique number is React's stable key. */}
          {flights.map((f) => (
            <tr key={f.no}>
              <td>
                <b>AL {f.no}</b>
              </td>
              <td>
                <b>{f.from}</b>
                <small>
                  {cityLabel(f.from)} · {api.time(f.dep)}
                </small>
              </td>
              <td>
                <b>{f.to}</b>
                <small>
                  {cityLabel(f.to)} · {api.time(f.arr)}
                </small>
              </td>
              <td>{api.duration(f.arr - f.dep)}</td>
            </tr>
          ))}
        </tbody>
      </table>
      {/* Explain an empty schedule while keeping the column headings visible. */}
      {!flights.length && (
        <div className="empty">No flights in this schedule.</div>
      )}
    </div>
  );
}
