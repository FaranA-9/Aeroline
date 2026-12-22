// Browser entry point: load CSS in order, initialize C++, then mount the GUI.
import React from "react";
import { createRoot } from "react-dom/client";
import * as api from "./airline_api.js";
import App from "./App.jsx";
import "./styles/01-theme.css";
import "./styles/02-explore.css";
import "./styles/03-pages.css";
import "./styles/04-responsive.css";

// Do not render App until the real C++ program has initialized its databases.
const root = createRoot(document.getElementById("root"));
root.render(
  <div className="empty boot-screen">
    <h3>Loading Aeroline…</h3>
    <p>Starting airline database.</p>
  </div>,
);
api
  .initBackend()
  .then(() => root.render(<App />))
  .catch((error) => {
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
// Register the existing caching worker in production only, not during development.
if ("serviceWorker" in navigator && import.meta.env.PROD)
  navigator.serviceWorker.register("/sw.js").catch(() => {});
