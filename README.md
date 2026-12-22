<div align="center">
  <img src="public/assets/icon.png" width="64" alt="">
  <h1>Aeroline</h1>
  <p>Explore flights across Pakistan, compare connections and manage simulated bookings.</p>
  <p><strong>8 cities &nbsp; · &nbsp; 19 daily flights &nbsp; · &nbsp; One C++ engine for the browser and terminal</strong></p>
  <p><a href="https://github.com/FaranA-9/Aeroline/releases/download/v1.0.0/Aeroline-Demo.mp4">▶ Watch the demo</a> &nbsp; · &nbsp; <a href="#run-locally">Quick start</a> &nbsp; · &nbsp; <a href="docs/CODE_WALKTHROUGH.md">Code walkthrough</a></p>
</div>

![Aeroline’s Explore page showing the 07:00 nonstop flight from Lahore to Karachi](docs/explore.jpg)

## Try a booking

1. In **Explore**, search **Lahore → Karachi**. Select flight **AL 111**, departing at 07:00 and arriving at 08:30.
2. Book a one-way trip with a sample passenger name. Open **Reservations** to look up the itinerary.
3. Open **Passengers** and choose flight **111**. You’ll find the passenger listed by surname. Cancel the booking in **Reservations** and check the list again.

The browser saves bookings in `localStorage` across visits. Clearing site data deletes them. Terminal bookings last until you exit. Neither interface sends passenger details to an airline or syncs bookings between devices.

## Why timing matters

**Quetta → Peshawar** takes **4 h 30 min** with a change in Karachi. The planner counts time between flights and requires at least 30 minutes for a connection.

| Local time | Journey | Duration |
| --- | --- | ---: |
| 12:00–13:15 | **AL 901** · Quetta → Karachi | 1 h 15 min |
| 13:15–14:30 | Layover in Karachi | 1 h 15 min |
| 14:30–16:30 | **AL 604** · Karachi → Peshawar | 2 h |

Now try **Lahore → Skardu**. The cities are connected through Islamabad, but the direct flight from Lahore arrives at 18:20. The flight to Skardu left at 09:30. Aeroline only plans same-day journeys.

| In the app | What the engine checks |
| --- | --- |
| [Cities](backend/task04_reachable_cities.cpp) | Depth-first search follows every outbound link, regardless of departure time. |
| [Shortest path](backend/task05_shortest_path.cpp) | A timetable-aware Dijkstra search compares elapsed time from first takeoff to final arrival, including layovers. |
| [Find a route](backend/task06_find_route.cpp) | Bookable trips allow a direct flight or one connection in each direction. Shortest paths with more stops are for planning only. |

## Run locally

Run the commands below from the repository root.

### Web app

With Node.js 22 and npm installed, start the Vite development server and open the local URL it prints.

```sh
npm ci
npm run dev
```

The repository includes [the compiled WebAssembly module](public/airline.wasm), so you can run the app without a C++ compiler. To build the static site, run `npm run build` and deploy the contents of `dist/`.

### Terminal

With Make and a C++17 compiler installed, run the following commands.

```sh
make
./aeroline
```

Enter dates as `MMDD` (for example, `1225` for 25 December). Choose `1` for a one-way trip or `0` for a round trip. At the main menu, enter `0` to exit.

## Where bookings are stored

The web app saves reservations in the current browser’s `localStorage` and restores them on reload. Clearing site data removes them. Terminal reservations last until you exit the program. Bookings stay local to each interface and never reach a real airline.

## How it works

```mermaid
flowchart LR
    A[React interface] --> B[JavaScript API]
    B <--> C[(Browser storage)]
    B --> D[WebAssembly bridge]
    D --> E[C++17 routing and reservations]
    F[Terminal menu] --> E
```

The browser runs the compiled engine locally. The terminal links the same source files into a native executable. To change the network, edit the [flight timetable](backend/flight_database.cpp) and rebuild both targets.

<details>
<summary><strong>Rebuild and test the engine</strong></summary>


See the [file reference](docs/FILE_REFERENCE.md) for build settings and the [WebAssembly bridge](backend/webassembly_bridge.cpp) for browser commands.

After changing the shared C++ code, rebuild the browser module before testing the web app. Run these commands after `npm ci`.

```sh
npm install --no-save @yowasp/clang@22.0.0-git20695-13
npm run build:wasm
```

Run `make test-native` to check the C++ implementation, including shortest journeys across all 56 ordered city pairs. Run `npm test` to check the compiled WebAssembly API and reservation persistence.

</details>
