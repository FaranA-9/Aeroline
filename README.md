# Aeroline

Aeroline is an airline reservation simulator with a React web app and a C++ terminal interface. Both use the same C++17 routing and booking code, which runs in the browser through WebAssembly.

[Watch the demo (MP4)](https://github.com/FaranA-9/Aeroline/releases/download/v1.0.0/Aeroline-Demo.mp4) · [Code walkthrough](docs/CODE_WALKTHROUGH.md) · [File reference](docs/FILE_REFERENCE.md) · [Project report (PDF)](docs/DSA%20Report.pdf)

## Explore the timetable

Browse arrivals and departures for 19 daily flights across 8 cities. Search for direct flights or connections, book a one-way or round trip, look up a passenger’s itinerary, or cancel a reservation. You can also view each flight’s passenger list in surname order.

Try **Quetta → Peshawar** to see how connections work.

| Flight | Departure | Arrival |
| --- | --- | --- |
| 901 | Quetta · 12:00 | Karachi · 13:15 |
| 604 | Karachi · 14:30 | Peshawar · 16:30 |

The trip takes **4 hours 30 minutes**, including a 75-minute layover in Karachi. Connections require at least 30 minutes between flights.

The route planner distinguishes cities connected by the flight network from those you can reach before the end of the day. For example, a path exists from Lahore to Skardu, but the flights don’t line up for a same-day trip. The shortest-journey search can show longer chains of flights. Reservations allow at most one stop in each direction.

## Run locally

Run the commands below from the repository root.

### Web app

With Node.js and npm installed, start the Vite development server and open the local URL it prints.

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

## Development and testing

The [C++ backend](backend/) handles timetable searches, routing and reservations. The [React frontend](frontend/) calls it through a [WebAssembly bridge](backend/webassembly_bridge.cpp).

After changing the shared C++ code, rebuild the browser module before testing the web app. Run these commands after `npm ci`.

```sh
npm install --no-save @yowasp/clang@22.0.0-git20695-13
npm run build:wasm
```

Run `make test-native` to check the C++ implementation, including shortest journeys across all 56 ordered city pairs. Run `npm test` to check the compiled WebAssembly API and reservation persistence.
