# Aeroline — Airline Reservation System

[Watch demo (MP4)](https://github.com/FaranA-9/Aeroline/releases/download/v1.0.0/Aeroline-Demo.mp4) · [Project report (PDF)](docs/DSA%20Report.pdf)

**EE222 · Data Structures and Algorithms · GIK Institute**

Aeroline is a C++ airline reservation system with a terminal menu and a responsive website. Both interfaces use the same C++ database and algorithms. The website uses WebAssembly (compiled C++ that runs in your browser), not a separate JavaScript implementation of the coursework.

The course timetable contains 8 cities and 19 flights. All ten required operations have their own numbered C++ source file, matching the project brief and terminal menu. The original GUI, timetable and algorithms are retained.

## 1. Start here

| What do you want to do? | Go to |
| --- | --- |
| Run the C++ project for the viva | [Run the console](#2-run-the-c-console) |
| Put the website online for your instructor | [Deploy to Netlify](#3-deploy-to-netlify) |
| Change the website design | [Edit the project](#5-edit-the-project) |
| Understand the C++ algorithms | [Code walkthrough](docs/CODE_WALKTHROUGH.md) |
| Locate a required assignment operation | [Requirements checklist](#6-project-requirements) |
| Understand the build/configuration files | [File reference](docs/FILE_REFERENCE.md) |

### Folder structure

```text
Aeroline/
├── README.md                       Start here
├── backend/                        Actual C++ coursework
│   ├── airline_database.h           Shared structures, constants and prototypes
│   ├── flight_database.cpp          Hash table, timetable, flight nodes and binary search
│   ├── reservation_database.cpp     Reservation nodes, sorted list and count updates
│   ├── task01_list_cities.cpp        All serviced cities (insertion sort and table)
│   ├── task02_departures.cpp         Departure list in time order
│   ├── task03_arrivals.cpp           Arrival list in time order
│   ├── task04_reachable_cities.cpp   Reachable cities (recursive DFS)
│   ├── task05_shortest_path.cpp      Shortest elapsed journey (Dijkstra)
│   ├── task06_find_route.cpp         Direct or one-stop route (30-minute layover)
│   ├── task07_make_reservation.cpp   Create/validate a passenger reservation
│   ├── task08_print_schedule.cpp     Print a passenger’s itinerary
│   ├── task09_delete_reservation.cpp Delete by name or booking ID
│   ├── task10_print_passengers.cpp   Print passengers in surname order
│   ├── console_input.h               Shared validated terminal input
│   ├── console_main.cpp              Numbered menu and program entry point
│   └── webassembly_bridge.cpp        C++ ↔ JSON communication for the GUI
├── frontend/                       All editable website code
│   ├── main.jsx                     Website startup and imports
│   ├── App.jsx                      GUI pages, form state and event handlers
│   ├── airline_api.js               Calls C++ and saves browser reservations
│   ├── display_helpers.js           Date, city-code and duration formatting
│   ├── components/
│   │   ├── Icon.jsx                 Small SVG icons
│   │   └── FlightComponents.jsx     City picker, route card and flight table
│   └── styles/
│       ├── 01-theme.css             Colours, fonts, navigation
│       ├── 02-explore.css           Hero, search panel and flight cards
│       ├── 03-pages.css             Tables, city cards, bookings, modal
│       └── 04-responsive.css        Desktop/tablet/phone layout
├── public/                         Files copied directly into the website build
│   ├── assets/                     Hero photo and app icons
│   ├── airline.wasm                Precompiled C++ backend (generated)
│   ├── manifest.webmanifest         Existing app metadata
│   └── sw.js                       Existing asset caching
├── docs/                           Updated report, walkthrough and file reference
├── scripts/                        WebAssembly compiler helper
├── tests/                          C++ and web integration tests
├── dist/                           Ready-to-deploy website (generated)
├── index.html                      Initial HTML document
├── Makefile                        C++ build shortcuts
├── package.json                    JavaScript build scripts and dependencies
├── package-lock.json               Exact dependency versions (generated)
├── netlify.toml                    Netlify build settings
└── .gitignore                      Files Git should ignore
```

## 2. Run the C++ console

**Requirements:** a C++17 compiler (g++ or clang++). No Node.js, third-party C++ libraries or internet needed.

Open a terminal in the extracted Aeroline folder, then:

```sh
make
./aeroline
```

Alternatively compile explicitly (works with g++ on macOS, Linux and Windows with MinGW):

```sh
g++ -std=c++17 backend/console_main.cpp backend/flight_database.cpp backend/reservation_database.cpp backend/task*.cpp -o aeroline
./aeroline
```

On Windows, change the executable name to `aeroline.exe` and run `.\aeroline.exe`. In an IDE, add console_main.cpp, flight_database.cpp, reservation_database.cpp, all ten task*.cpp files and both headers to a console project. The task files are parts of one program, not ten standalone executables. Do not add the web bridge or test file as a second entry point.

The numbered menu corresponds to the ten assignment requirements. Enter city names (capitalization does not matter), dates as MMDD (1225 = 25 December), and 1 for one-way or 0 for round-trip. Enter 0 to exit.

## 3. Deploy to Netlify

### Manual deployment

1. Run `npm ci` and then `npm run build` from the project root to generate `dist`.
2. Visit [Netlify Drop](https://app.netlify.com/drop) and sign in.
3. Drag the **dist** folder (not the whole project) into the drop area.
4. Open the generated URL on your laptop or phone. Share that URL with your instructor.

The folder includes the compiled C++ backend, frontend and assets. No server or API keys are needed.

### Git-based deployment

Upload the source project to your Git repository, including `public/airline.wasm`. In Netlify use the project root, build command `npm run build`, publish directory `dist`. The included netlify.toml supplies those settings automatically. The build uses Node.js 22. Vercel can also build the same Vite project with output directory dist.

## 4. Run or rebuild the editable website

Install Node.js 22 or newer. In the Aeroline folder:

```sh
npm ci
npm run dev
```

Open the localhost URL shown by Vite. Do not double-click index.html: the website needs HTTP to load modules and WebAssembly.

After changing the GUI:
```sh
npm run build
```

To preview the production build locally:
```sh
npm run preview
```

Upload the new dist folder to Netlify when your changes are ready.

### After changing any C++ code

The compiler is optional: the ZIP already contains the WebAssembly binary. If you edit C++ source, rebuild it so your web app matches the terminal program.

```sh
npm ci
npm install --no-save @yowasp/clang@22.0.0-git20695-13
npm run build:wasm
npm test
npm run build
```

The compiler helper reads both shared database modules, all ten task files, both headers and the web bridge (not console_main.cpp). It emits `public/airline.wasm`. Vite then copies this into dist. Never edit a .wasm file or the generated dist bundle manually.

If you already have WASI SDK installed, the equivalent command is:

```sh
"$WASI_SDK_PATH/bin/clang++" -std=c++17 -O2 -fno-exceptions -mexec-model=reactor -Wl,--export=web_input -Wl,--export=web_call backend/flight_database.cpp backend/reservation_database.cpp backend/task*.cpp backend/webassembly_bridge.cpp -o public/airline.wasm
```

## 5. Edit the project

| Change | Where to edit |
| --- | --- |
| Flight numbers, cities and timetable | ReadFlightData() in backend/flight_database.cpp |
| Maximum cities/flights or minimum layover | Constants in backend/airline_database.h |
| Reachability, shortest path or route rules | backend/task04_reachable_cities.cpp, task05_shortest_path.cpp, task06_find_route.cpp |
| Reservation validation | backend/task07_make_reservation.cpp |
| Reservation sorting, node allocation and passenger counts | backend/reservation_database.cpp |
| Reservation printing or deletion | backend/task08_print_schedule.cpp, task09_delete_reservation.cpp |
| Console menu / common input helpers | backend/console_main.cpp / console_input.h (booking prompts live in tasks 7–9) |
| Headlines, navigation, button text, form inputs | frontend/App.jsx |
| Flight display and city dropdown | frontend/components/FlightComponents.jsx |
| Brand colours and fonts | frontend/styles/01-theme.css |
| Hero photo and search layout | frontend/styles/02-explore.css and public/assets/coast.webp |
| Booking forms, tables and content panels | frontend/styles/03-pages.css |
| Mobile layout and breakpoints | frontend/styles/04-responsive.css |
| City labels and airport codes | cityInfo in frontend/airline_api.js |

Comments explain the significant blocks and how data flows between them. JSON files cannot contain comments without becoming invalid; their fields are explained in the [file reference](docs/FILE_REFERENCE.md). Generated binaries, images, lockfiles and compressed production code are not hand-edited source.

## 6. Project requirements

| # | Required operation | Main C++ function | Source | Marks | Website |
|---|---|---|---|---:|---|
| 1 | List serviced cities | DisplayAllCities | [task01_list_cities.cpp](backend/task01_list_cities.cpp) | 5 | Cities |
| 2 | Departures in time order | DisplayDepartureList | [task02_departures.cpp](backend/task02_departures.cpp) | 10 | Flight schedule → Departures |
| 3 | Arrivals in time order | DisplayArrivalList | [task03_arrivals.cpp](backend/task03_arrivals.cpp) | 10 | Flight schedule → Arrivals |
| 4 | Cities reachable from a city | DFS / DisplayCitiesFrom | [task04_reachable_cities.cpp](backend/task04_reachable_cities.cpp) | 10 | Cities → Reachable from |
| 5 | Shortest path between cities | ShortestPath / DisplayShortestPath | [task05_shortest_path.cpp](backend/task05_shortest_path.cpp) | 10 | Explore → Shortest path |
| 6 | Find route between cities | FindRoute / FindRoutes | [task06_find_route.cpp](backend/task06_find_route.cpp) | 10 | Explore → Find a route |
| 7 | Make reservation | MakeReservation / CreateReservation | [task07_make_reservation.cpp](backend/task07_make_reservation.cpp) | 10 | Select flight → Confirm reservation |
| 8 | Passenger reservation schedule | PrintSchedule / PrintReservation | [task08_print_schedule.cpp](backend/task08_print_schedule.cpp) | 5 | Reservations → Search |
| 9 | Delete passenger reservation | DeleteReserve / DeleteReservationByName | [task09_delete_reservation.cpp](backend/task09_delete_reservation.cpp) | 10 | Reservations → Delete |
| 10 | List passengers on a flight | PrintPassengers | [task10_print_passengers.cpp](backend/task10_print_passengers.cpp) | 10 | Passengers |

The ten software tasks are worth 90 marks; the viva/quiz is worth the remaining 10 marks. Task 11 is the viva/quiz, not an additional C++ operation.

**Important:** operations 4, 5 and 6 answer different questions:
- DFS: is there any connection in the directed city graph, regardless of time?
- Dijkstra: what is the minimum elapsed same-day journey time with valid layovers?
- FindRoute: a direct flight if available, otherwise a valid one-stop flight (at least 30 minutes between flights).

All coursework algorithms are in C++. The JavaScript layer displays their results and manages browser inputs. The web bridge uses the same underlying functions and structures rather than capturing terminal output.

## 7. Demo for the viva

| Step | Try this | Expected result |
| --- | --- | --- |
| 1 | List cities | 8 cities |
| 2 | Lahore departures | 07:00, 08:00, 09:00, 13:00, 17:30 |
| 3 | Lahore arrivals | 07:45, 15:50 |
| 4 | Reachable from Lahore | All 7 other cities |
| 5 | Shortest path Quetta → Peshawar | Quetta → Karachi → Peshawar, 4h 30m |
| 6 | Find Lahore → Karachi | Direct flight 111, 07:00–08:30 |
| 7 | Book a passenger on that flight | Booking creates a linked-list node |
| 8 | Search by passenger name | Stored outbound/return itinerary |
| 9 | List passengers on flight 111 | The booked passenger appears |
| 10 | Delete booking, check passengers again | Passenger gone; count decremented |

For a connection, try Quetta → Peshawar: flights 901 and 604, 12:00–13:15 and 14:30–16:30; layover is 75 minutes. Lahore → Skardu is graph-reachable but has no valid same-day journey in this timetable.

## 8. Test the code

The current build was checked with the native test suite and the WebAssembly integration test after the numbered-file reorganization.

```sh
make test-native
npm ci
npm test
```

The native tests check the hash table, sorted linked lists, binary search, all 56 distinct city pairs against an independent path search, direct/connecting routes, layover boundaries, booking validation, passenger sorting and deletion. The JavaScript tests load the actual compiled WebAssembly binary and check the same API used by the GUI, including saving and reloading bookings.

## 9. Reservations and limitations

- The terminal stores reservations in a C++ linked list for the current program session.
- The website stores a JSON snapshot in the current browser's localStorage (`aeroline-reservations-v2`). On reload it restores the C++ linked list and recalculates counts.
- Bookings are not synced between different browsers or devices. Clearing site data removes them. No central server/database is included.
- Flights repeat daily using the supplied timetable; no overnight flights are modeled. Journey time includes valid layovers, not waiting before the first departure.
- Console dates use MMDD in the same calendar year. The website adds a booking ID and calendar-year fields to the required reservation structure for its existing UI.
- The reservation stores at most two legs each way. A shortest path can have more legs and is informational.
- These are course demonstration flights, not real airline bookings.

For explanations of pointers, Dijkstra, hashing and the GUI flow, continue with [CODE_WALKTHROUGH.md](docs/CODE_WALKTHROUGH.md). See the [project report](docs/DSA%20Report.pdf).
