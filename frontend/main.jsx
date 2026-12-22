// Browser entry point: load CSS in order, initialize C++, then mount the GUI.
import React from "react";
import { createRoot } from "react-dom/client";
import * as api from "./airline_api.js";
import App from "./App.jsx";

// Load shared styles first so page and mobile rules can override them.
import "./styles/01-theme.css";
import "./styles/02-explore.css";
import "./styles/03-pages.css";
import "./styles/04-responsive.css";

// Use one React root for loading, startup errors and the running app.
const root = createRoot(document.getElementById("root"));

root.render(
  <div className="empty boot-screen">
    <h3>Loading Aeroline…</h3>
    <p>Starting airline database.</p>
  </div>,
);

// App reads flight data on its first render, so wait for initialization.
api
  .initBackend()
  .then(() => root.render(<App />))
  .catch((error) => {
    // Show the error and let the user retry the entire startup sequence.
    console.error(error);
    root.render(
      <div className="empty boot-screen">
        <h3>Unable to start Aeroline.</h3>
        <p>{error.message}</p>
        <button className="btn primary" onClick={() => location.reload()}>
          Try again
        </button>
      </div>,
    );
  });

// Skip caching in development so edits appear without an old worker response.
if ("serviceWorker" in navigator && import.meta.env.PROD)
  navigator.serviceWorker.register("/sw.js").catch(() => {});
