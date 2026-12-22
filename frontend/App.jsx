import React, { useState, useEffect, useRef } from "react";
import * as api from "./airline_api.js";
import { I } from "./components/Icon.jsx";
import {
  CitySelect,
  RouteCard,
  FlightTable,
} from "./components/FlightComponents.jsx";
import { cityLabel, today, elapsed } from "./display_helpers.js";

// React manages the screens and forms. C++ handles flight queries and bookings.
export default function App() {
  // The form starts on Explore with Lahore and Karachi selected.
  const [page, setPage] = useState("explore"),
    [mode, setMode] = useState("route"),
    [from, setFrom] = useState("Lahore"),
    [to, setTo] = useState("Karachi");

  // Keep the last submitted query separate from edits still in the form.
  const [query, setQuery] = useState({
      from: "Lahore",
      to: "Karachi",
      mode: "route",
    }),
    // The initializer runs the default search when App first mounts.
    [results, setResults] = useState(() => api.findRoute("Lahore", "Karachi")),
    [error, setError] = useState(""),
    [menu, setMenu] = useState(false);

  // Schedule and Network share a city so switching pages keeps the selection.
  const [scheduleCity, setScheduleCity] = useState("Lahore"),
    [scheduleMode, setScheduleMode] = useState("departures");

  // Track saved bookings, the passenger list selection and feedback messages.
  const [res, setRes] = useState(() => api.getReservations()),
    [filter, setFilter] = useState(""),
    [flightNo, setFlightNo] = useState(String(api.flights[0].no)),
    [modal, setModal] = useState(null),
    [toast, setToast] = useState(""),
    [bookError, setBookError] = useState("");

  // Keep the booking form separate from saved reservations until confirmation.
  const [first, setFirst] = useState(""),
    [last, setLast] = useState(""),
    [date, setDate] = useState(today()),
    [trip, setTrip] = useState("oneway"),
    [returnDate, setReturnDate] = useState(today()),
    [returnChoice, setReturnChoice] = useState("0");

  // This ref lets search scroll to the results after React renders them.
  const resultsRef = useRef(null);

  // Switch pages without reloading or losing the in-memory C++ database.
  function navigate(p) {
    setPage(p);
    // Close the mobile menu and clear search feedback when changing pages.
    setMenu(false);
    setError("");
    window.scrollTo({ top: 0, behavior: "smooth" });
  }

  // Read selected cities and call either FindRoute or Dijkstra through WASM.
  function search(
    e,
    fromOverride = from,
    toOverride = to,
    modeOverride = mode,
  ) {
    // Prevent native form submission (which would refresh the page and reset state).
    e?.preventDefault();
    // Reject identical endpoints before replacing the previous results.
    if (fromOverride === toOverride) {
      setError("Choose two different cities.");
      return;
    }
    setError("");
    // Save submitted selections separately so labels still match displayed results
    // while the user changes the search form.
    setQuery({ from: fromOverride, to: toOverride, mode: modeOverride });
    // The chosen mode determines which C++ algorithm supplies the cards.
    setResults(
      modeOverride === "shortest"
        ? api.shortestPath(fromOverride, toOverride)
        : api.findRoute(fromOverride, toOverride),
    );
    // Wait briefly for React to update the results before scrolling to them.
    setTimeout(
      () =>
        resultsRef.current?.scrollIntoView({
          behavior: "smooth",
          block: "nearest",
        }),
      80,
    );
  }

  // Shortcut cards use the same search handler as the main form.
  function quick(a, b) {
    // Pass the new cities explicitly: state updates are not guaranteed to be immediate.
    setFrom(a);
    setTo(b);
    setMode("route");
    setPage("explore");
    search(null, a, b, "route");
  }

  // Open booking dialog for the selected C++ route and clear previous inputs.
  function startBook(legs) {
    // A non-null modal value opens the dialog and stores the selected itinerary.
    setModal({ legs });
    setFirst("");
    setLast("");
    setDate(today());
    setReturnDate(today());
    setTrip("oneway");
    setReturnChoice("0");
    setBookError("");
  }

  // For a round trip, ask C++ for the reverse route. On the same day,
  // omit reverse departures that occur before the outbound arrival.
  // With no itinerary selected, the dialog needs no return options.
  const returns = modal
    ? api
        .findRoute(modal.legs.at(-1).to, modal.legs[0].from)
        .filter(
          (legs) => returnDate !== date || legs[0].dep >= modal.legs.at(-1).arr,
        )
    : [];

  // Validate visible form fields, then request the C++ reservation operation.
  function book(e) {
    e.preventDefault();
    if (!first.trim() || !last.trim())
      return setBookError("Please enter both names.");
    // ISO dates sort by year, month and day, so strings can be compared directly.
    if (date < today()) return setBookError("Choose today or a future date.");
    if (trip === "roundtrip" && (!returns.length || returnDate < date))
      return setBookError("Choose a valid return trip and date.");
    try {
      // Send flight objects through the API, which extracts IDs and validates them in C++.
      api.saveReservation({
        first: first.trim(),
        last: last.trim(),
        date,
        trip,
        legs: modal.legs,
        returnDate: trip === "roundtrip" ? returnDate : null,
        // Use the first return route if the selected index is no longer available.
        returnLegs:
          trip === "roundtrip"
            ? returns[Number(returnChoice)] || returns[0]
            : [],
      });
      // Refresh rendered reservations from the authoritative C++ linked list.
      setRes(api.getReservations());
      setModal(null);
      setToast("Reservation created");
      navigate("reservations");
    } catch (error) {
      // Keep the dialog open so the passenger can correct the booking.
      setBookError(error.message || "Unable to create reservation.");
    }
  }

  // Cancel the old timer so a new notification gets the full 3.5 seconds.
  useEffect(() => {
    if (!toast) return;
    const id = setTimeout(() => setToast(""), 3500);
    return () => clearTimeout(id);
  }, [toast]);

  // Listen for Escape only while the booking dialog is open.
  useEffect(() => {
    if (!modal) return;
    function esc(e) {
      if (e.key === "Escape") setModal(null);
    }
    window.addEventListener("keydown", esc);
    return () => window.removeEventListener("keydown", esc);
  }, [modal]);

  // Central navigation menu. Each page below matches one or more project tasks.
  const nav = [
    ["explore", "Explore"],
    ["schedule", "Flight schedule"],
    ["network", "Cities"],
    ["reservations", "Reservations"],
    ["passengers", "Passengers"],
  ];

  // Filter displayed reservations by passenger name or existing booking reference.
  // filter creates a display-only subset; it does not alter the C++ list.
  const matching = res.filter((r) =>
    (r.first + " " + r.last + " " + r.id)
      .toLowerCase()
      .includes(filter.toLowerCase()),
  );

  // Run only the queries needed by the visible page.
  const reachableCities = page === "network" ? api.reachable(scheduleCity) : [];
  const passengers = page === "passengers" ? api.getPassengers(flightNo) : [];
  const displayedFlights =
    page === "schedule"
      ? scheduleMode === "all"
        ? api.flights
        : api.schedule(scheduleCity, scheduleMode)
      : [];

  // Keep navigation and the footer visible while the selected page changes.
  return (
    <div className="site">
      {/* Desktop and mobile share the same page links and active selection. */}
      <header className="nav-wrap">
        <div className="nav">
          <button
            className="brand"
            onClick={() => navigate("explore")}
            aria-label="Aeroline home"
          >
            <span className="brand-mark">
              <I name="plane" size={25} />
            </span>
            <span>
              aeroline<span className="brand-dot">.</span>
            </span>
          </button>
          {/* On phones, the menu button toggles the CSS class that reveals these links. */}
          <nav className={menu ? "open" : ""}>
            {nav.map(([p, l]) => (
              <button
                key={p}
                onClick={() => navigate(p)}
                className={page === p ? "active" : ""}
              >
                {l}
              </button>
            ))}
          </nav>
          <div className="nav-right">
            <button
              className="hamburger icon-button"
              onClick={() => setMenu(!menu)}
              aria-label="Toggle menu"
            >
              <I name={menu ? "x" : "menu"} />
            </button>
          </div>
        </div>
      </header>
      <main className="container">
        {page === "explore" ? (
          <>
            {/* The overlay keeps the heading readable over the background photo. */}
            <section className="hero">
              <div className="hero-overlay" />
              <div className="hero-content">
                <span className="hero-kicker">
                  <span className="hero-line" /> YOUR NEXT CONNECTION
                </span>
                <h1>
                  Every journey
                  <br />
                  starts somewhere<span>.</span>
                </h1>
                <p>
                  Explore routes, discover connections and find your way across
                  Pakistan.
                </p>
              </div>
            </section>

            {/* Switching tabs changes the next search and clears the previous error. */}
            <section className="search-box">
              <div
                className="search-modes"
                role="tablist"
                aria-label="Search type"
              >
                <button
                  className={mode === "route" ? "selected" : ""}
                  onClick={() => {
                    setMode("route");
                    setError("");
                  }}
                  role="tab"
                  aria-selected={mode === "route"}
                >
                  <I name="plane" size={19} /> Find a route
                </button>
                <button
                  className={mode === "shortest" ? "selected" : ""}
                  onClick={() => {
                    setMode("shortest");
                    setError("");
                  }}
                  role="tab"
                  aria-selected={mode === "shortest"}
                >
                  <I name="route" size={19} /> Shortest path
                </button>
              </div>
              {/* onSubmit handles both pressing Enter and clicking the submit button. */}
              <form className="search-form" onSubmit={search}>
                <CitySelect
                  label="Departing from"
                  value={from}
                  onChange={(v) => {
                    setFrom(v);
                    setError("");
                  }}
                />
                {/* Explicit button type prevents swapping from submitting the form. */}
                <button
                  type="button"
                  className="swap icon-button"
                  aria-label="Swap cities"
                  onClick={() => {
                    // Both setters read the current render, so neither city is overwritten.
                    setFrom(to);
                    setTo(from);
                    setError("");
                  }}
                >
                  <I name="swap" size={22} />
                </button>
                <CitySelect
                  label="Travelling to"
                  value={to}
                  onChange={(v) => {
                    setTo(v);
                    setError("");
                  }}
                />
                {/* Match the instructions and submit button to the selected algorithm. */}
                <div className="search-description">
                  <I name={mode === "route" ? "ticket" : "clock"} size={22} />
                  <div>
                    <b>
                      {mode === "route"
                        ? "Direct or connecting"
                        : "Fastest journey"}
                    </b>
                    <small>
                      {mode === "route"
                        ? "Up to one stop"
                        : "By total travel time"}
                    </small>
                  </div>
                </div>
                <button className="btn primary search-btn" type="submit">
                  <I name="search" size={22} />
                  <span>
                    {mode === "route" ? "Find flights" : "Find shortest path"}
                  </span>
                </button>
              </form>

              {/* Announce validation errors without clearing the previous results. */}
              {error && (
                <p className="error" role="alert">
                  {error}
                </p>
              )}
            </section>

            {/* Use the submitted query so editing the form leaves these labels accurate. */}
            <section className="results-section" ref={resultsRef}>
              <div className="section-head">
                <div>
                  <div className="eyebrow">
                    {query.mode === "route" ? "FLIGHT SEARCH" : "PATH EXPLORER"}
                  </div>
                  <h2>
                    {query.from} <span className="heading-arrow">→</span>{" "}
                    {query.to}
                  </h2>
                  <p>
                    {results.length
                      ? query.mode === "shortest"
                        ? "Fastest valid same-day journey"
                        : results.length +
                          " available " +
                          (results.length === 1 ? "route" : "routes")
                      : "No matching routes"}{" "}
                    · Daily timetable
                  </p>
                </div>
                <button
                  className="btn text-btn"
                  onClick={() => navigate("schedule")}
                >
                  View flight schedule
                </button>
              </div>
              <div className="results-layout">
                <div className="result-grid">
                  {/* Route results allow booking. Dijkstra results show the city sequence. */}
                  {results.length ? (
                    results.map((legs, i) => (
                      <RouteCard
                        key={i}
                        legs={legs}
                        book={query.mode === "route"}
                        onBook={startBook}
                        shortest={query.mode === "shortest"}
                      />
                    ))
                  ) : (
                    <div className="empty panel">
                      <I name="route" size={32} />
                      <h3>No route found</h3>
                      <p>
                        Try another city pair. Some connections are unavailable
                        in the daily timetable.
                      </p>
                    </div>
                  )}
                </div>
                {/* Each shortcut fills both fields and runs a route search immediately. */}
                <aside className="side-card">
                  <div className="side-head">
                    <I name="globe" size={22} />
                    <h3>Explore connections</h3>
                  </div>
                  {[
                    ["Lahore", "Islamabad"],
                    ["Karachi", "Islamabad"],
                    ["Peshawar", "Karachi"],
                  ].map(([a, b]) => (
                    <button
                      key={a + b}
                      className="quick-route"
                      onClick={() => quick(a, b)}
                    >
                      <div>
                        <b>
                          {cityLabel(a)} <span>→</span> {cityLabel(b)}
                        </b>
                        <small>
                          {a} to {b}
                        </small>
                      </div>
                      <I name="arrow" size={18} />
                    </button>
                  ))}
                </aside>
              </div>
            </section>
          </>
        ) : (
          <>
            {/* Reuse the banner layout and vary its text by page. */}
            <section className="sub-hero">
              <div className="sub-hero-inner">
                <span className="eyebrow">AEROLINE</span>
                <h1>
                  {page === "schedule"
                    ? "Flight schedule"
                    : page === "network"
                      ? "City network"
                      : page === "reservations"
                        ? "Your reservations"
                        : "Passenger lists"}
                </h1>
                <p>
                  {page === "schedule"
                    ? "Browse departures, arrivals and flight details."
                    : page === "network"
                      ? "Discover cities served by Aeroline and reachable destinations."
                      : page === "reservations"
                        ? "View or manage reservations created in this browser."
                        : "Find passengers on a selected flight, sorted by last name."}
                </p>
              </div>
            </section>

            {/* Tasks 2 and 3: departure and arrival tables from C++ */}
            {page === "schedule" && (
              <section className="panel content-panel">
                <div className="toolbar">
                  {/* The schedule mode selects departures, arrivals or the full timetable. */}
                  <div className="segment">
                    {["departures", "arrivals", "all"].map((m) => (
                      <button
                        key={m}
                        onClick={() => setScheduleMode(m)}
                        className={scheduleMode === m ? "selected" : ""}
                      >
                        {m[0].toUpperCase() + m.slice(1)}
                      </button>
                    ))}
                  </div>
                  {/* Only departures and arrivals need a city filter. */}
                  {scheduleMode !== "all" && (
                    <label className="select-label">
                      City
                      <select
                        value={scheduleCity}
                        onChange={(e) => setScheduleCity(e.target.value)}
                      >
                        {api.cities.map((c) => (
                          <option key={c.name}>{c.name}</option>
                        ))}
                      </select>
                    </label>
                  )}
                </div>
                <FlightTable flights={displayedFlights} />
              </section>
            )}

            {/* Tasks 1 and 4: served cities and DFS reachability */}
            {page === "network" && (
              <section className="panel content-panel">
                <div className="section-head">
                  <div>
                    <h2>Served cities</h2>
                    <p>{api.cities.length} cities in the network</p>
                  </div>
                  <label className="select-label">
                    Reachable from
                    <select
                      value={scheduleCity}
                      onChange={(e) => setScheduleCity(e.target.value)}
                    >
                      {api.cities.map((c) => (
                        <option key={c.name}>{c.name}</option>
                      ))}
                    </select>
                  </label>
                </div>
                {/* Compare each city with the DFS result from the selected starting city. */}
                <div className="city-grid">
                  {api.cities.map((c) => (
                    <div className="network-city" key={c.name}>
                      <span className="airport-code">{c.code}</span>
                      <div>
                        <h3>{c.name}</h3>
                        <small>{c.region}</small>
                      </div>
                      <span
                        className={
                          "tag " +
                          (reachableCities.includes(c.name) ? "best" : "")
                        }
                      >
                        {c.name === scheduleCity
                          ? "Origin"
                          : reachableCities.includes(c.name)
                            ? "Reachable"
                            : "Unreachable"}
                      </span>
                      {/* The starting city's own card picks another city to avoid a self-route. */}
                      <button
                        className="btn outline"
                        onClick={() =>
                          quick(
                            c.name === scheduleCity ? c.name : scheduleCity,
                            c.name === scheduleCity
                              ? api.cities.find((x) => x.name !== c.name).name
                              : c.name,
                          )
                        }
                      >
                        Explore route
                      </button>
                    </div>
                  ))}
                </div>
              </section>
            )}

            {/* Tasks 8 and 9: display/search and delete reservation records */}
            {page === "reservations" && (
              <section className="panel content-panel">
                <div className="section-head">
                  <div>
                    <h2>Bookings</h2>
                    <p>
                      {res.length} reservation{res.length !== 1 ? "s" : ""} ·{" "}
                      {api.canStore
                        ? "Stored locally"
                        : "Session only (storage unavailable)"}
                    </p>
                  </div>
                  <button
                    className="btn primary"
                    onClick={() => navigate("explore")}
                  >
                    <I name="search" size={18} /> Find a flight
                  </button>
                </div>
                {/* Controlled input filters the displayed bookings on each keystroke. */}
                <label className="filter-input">
                  <I name="search" size={18} />
                  <input
                    value={filter}
                    onChange={(e) => setFilter(e.target.value)}
                    placeholder="Search by passenger or booking reference"
                    aria-label="Search reservations"
                  />
                </label>
                {matching.length ? (
                  <div className="booking-grid">
                    {/* Booking IDs keep each card tied to its passenger as the list changes. */}
                    {matching.map((r) => (
                      <article className="booking-card" key={r.id}>
                        <div className="route-card-head">
                          <div>
                            <b>
                              {r.first} {r.last}
                            </b>
                            <small>
                              {r.id} · {r.date}
                            </small>
                          </div>
                          <span className="tag best">
                            {r.trip === "roundtrip" ? "Round trip" : "One way"}
                          </span>
                        </div>
                        <h3>
                          {r.legs[0].from} → {r.legs.at(-1).to}
                        </h3>
                        <p>
                          {r.legs.map((l) => "AL " + l.no).join(" · ")} ·{" "}
                          {api.time(r.legs[0].dep)} –{" "}
                          {api.time(r.legs.at(-1).arr)}
                        </p>
                        {/* A connecting itinerary lists each leg separately. */}
                        {r.legs.length > 1 &&
                          r.legs.map((leg) => (
                            <p key={leg.no}>
                              AL {leg.no} · {leg.from} → {leg.to} ·{" "}
                              {api.time(leg.dep)} – {api.time(leg.arr)}
                            </p>
                          ))}

                        {/* The return schedule includes its date and every return flight. */}
                        {r.returnLegs?.length > 0 && (
                          <>
                            <p>
                              <b>Return {r.returnDate}</b>
                            </p>
                            {r.returnLegs.map((leg) => (
                              <p key={leg.no}>
                                AL {leg.no} · {leg.from} → {leg.to} ·{" "}
                                {api.time(leg.dep)} – {api.time(leg.arr)}
                              </p>
                            ))}
                          </>
                        )}

                        {/* Confirm before asking C++ to unlink/delete this booking. */}
                        <button
                          className="btn outline danger"
                          onClick={() => {
                            if (window.confirm("Delete this reservation?")) {
                              try {
                                // Refresh the list only after the backend accepts the deletion.
                                api.deleteReservation(r.id);
                                setRes(api.getReservations());
                                setToast("Reservation deleted");
                              } catch (error) {
                                setToast(error.message);
                              }
                            }
                          }}
                        >
                          <I name="trash" size={16} /> Delete reservation
                        </button>
                      </article>
                    ))}
                  </div>
                ) : (
                  <div className="empty">
                    <I name="ticket" size={34} />
                    <h3>
                      {res.length
                        ? "No matching reservations"
                        : "No reservations yet"}
                    </h3>
                    <p>
                      {res.length
                        ? "Try a different search."
                        : "Find a route and select a flight to create a booking."}
                    </p>
                  </div>
                )}
              </section>
            )}

            {/* Task 10 shows the passenger list for one selected flight number. */}
            {page === "passengers" && (
              <section className="panel content-panel">
                <div className="toolbar">
                  <label className="select-label">
                    Flight number
                    <select
                      value={flightNo}
                      onChange={(e) => setFlightNo(e.target.value)}
                    >
                      {api.flights.map((f) => (
                        <option key={f.no} value={f.no}>
                          AL {f.no} · {f.from} → {f.to}
                        </option>
                      ))}
                    </select>
                  </label>
                </div>
                <div className="table-wrap">
                  {/* Passenger rows come from the C++ filter in surname order. */}
                  <table>
                    <thead>
                      <tr>
                        <th>Last name</th>
                        <th>First name</th>
                        <th>Booking reference</th>
                      </tr>
                    </thead>
                    <tbody>
                      {passengers.map((r) => (
                        <tr key={r.id}>
                          <td>
                            <b>{r.last}</b>
                          </td>
                          <td>{r.first}</td>
                          <td>{r.id}</td>
                        </tr>
                      ))}
                    </tbody>
                  </table>
                  {/* Keep the flight selector available even if nobody has booked yet. */}
                  {!passengers.length && (
                    <div className="empty">
                      No passengers booked on this flight.
                    </div>
                  )}
                </div>
              </section>
            )}
          </>
        )}
      </main>
      <footer className="footer">
        <div className="footer-brand">
          <I name="plane" size={19} /> aeroline.
        </div>
        <span>Flight reservation simulator</span>
      </footer>

      {/* Task 7: reservation dialog. Uses the chosen route from C++ */}
      {/* A click outside the dialog closes it; inner clicks stop propagation. */}
      {modal && (
        <div className="modal-backdrop" onClick={() => setModal(null)}>
          <section
            className="modal"
            role="dialog"
            aria-modal="true"
            aria-labelledby="book-title"
            onClick={(e) => e.stopPropagation()}
          >
            <div className="modal-head">
              <div>
                <span className="eyebrow">RESERVATION</span>
                <h2 id="book-title">Reserve your flight</h2>
              </div>
              <button
                className="icon-button"
                aria-label="Close reservation"
                onClick={() => setModal(null)}
              >
                <I name="x" />
              </button>
            </div>
            {/* Show the selected flights so the passenger can check the itinerary. */}
            <div className="modal-route">
              <b>
                {modal.legs[0].from} → {modal.legs.at(-1).to}
              </b>
              <span>
                {modal.legs.map((x) => "AL " + x.no).join(" · ")} ·{" "}
                {elapsed(modal.legs)}
              </span>
            </div>
            {/* Each input updates the state that book reads on submission. */}
            <form onSubmit={book}>
              <div className="segment">
                <button
                  type="button"
                  className={trip === "oneway" ? "selected" : ""}
                  onClick={() => setTrip("oneway")}
                >
                  One way
                </button>
                <button
                  type="button"
                  className={trip === "roundtrip" ? "selected" : ""}
                  onClick={() => setTrip("roundtrip")}
                >
                  Round trip
                </button>
              </div>
              <div className="form-grid">
                <label>
                  First name
                  <input
                    value={first}
                    onChange={(e) => setFirst(e.target.value)}
                    required
                    maxLength={100}
                    autoFocus
                  />
                </label>
                <label>
                  Last name
                  <input
                    value={last}
                    onChange={(e) => setLast(e.target.value)}
                    required
                    maxLength={100}
                  />
                </label>

                {/* Moving departure past the return date moves both dates together. */}
                <label>
                  Departure date
                  <input
                    type="date"
                    min={today()}
                    value={date}
                    onChange={(e) => {
                      setDate(e.target.value);
                      if (returnDate < e.target.value)
                        setReturnDate(e.target.value);
                      setReturnChoice("0");
                    }}
                    required
                  />
                </label>

                {/* Only round trips require a return date and a return route. */}
                {trip === "roundtrip" && (
                  <label>
                    Return date
                    <input
                      type="date"
                      min={date}
                      value={returnDate}
                      onChange={(e) => {
                        setReturnDate(e.target.value);
                        setReturnChoice("0");
                      }}
                      required
                    />
                  </label>
                )}
              </div>
              {/* Each option identifies a complete return itinerary by its array index. */}
              {trip === "roundtrip" && (
                <label className="return-select">
                  Return flight
                  <select
                    value={returnChoice}
                    onChange={(e) => setReturnChoice(e.target.value)}
                  >
                    {returns.length ? (
                      returns.map((ls, i) => (
                        <option value={i} key={i}>
                          {ls.map((l) => "AL " + l.no).join(" + ")} ·{" "}
                          {api.time(ls[0].dep)} – {api.time(ls.at(-1).arr)}
                        </option>
                      ))
                    ) : (
                      <option>No valid return route</option>
                    )}
                  </select>
                </label>
              )}

              {/* Keep errors visible and disable confirmation if no return route exists. */}
              {bookError && <p className="error">{bookError}</p>}
              <button
                className="btn primary full"
                type="submit"
                disabled={trip === "roundtrip" && !returns.length}
              >
                Confirm reservation
              </button>
              <p className="modal-note">
                No real ticket is issued. Booking stays in this browser.
              </p>
            </form>
          </section>
        </div>
      )}

      {/* useEffect clears this status message after 3.5 seconds. */}
      {toast && (
        <div role="status" className="toast">
          <I name="check" size={19} />
          {toast}
        </div>
      )}
    </div>
  );
}
