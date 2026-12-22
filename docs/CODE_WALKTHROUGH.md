# Code walkthrough

Read the README first. This guide explains what happens in the code and why the data structures were chosen.

## 1. Overall control flow

**Console:** console_main.cpp → ReadFlightData() → numbered menu → corresponding C++ function → printed output.

**Website:** index.html → frontend/main.jsx → initBackend() → WebAssembly initialization → App.jsx → airline_api.js → webassembly_bridge.cpp → same C++ functions → JSON result → React updates the screen.

WebAssembly is a compiled format. The C++ code still runs the DSA operations, but in the browser instead of a native executable.

## 2. Flight database (operations 1–3)

Read airline_database.h and flight_database.cpp for shared structures and storage, then task01_list_cities.cpp, task02_departures.cpp and task03_arrivals.cpp for the three assigned operations.

- The **hash table** cityList has 30 slots. Hash sums lowercase character codes and takes the remainder after division by MAXCITY. If two cities hash to the same slot, use **linear probing** (try successive slots, wrapping to zero).
- An unused city slot has a null cityName. Each used slot contains two pointers: its departure list head and arrival list head.
- Every flight is allocated once using new. It has two independent next pointers. For example, Lahore → Karachi flight 111 appears in Lahore's departure list and Karachi's arrival list, but both point to the same flight record.
- InsertDeparture and InsertArrival maintain ascending time order as flights are added. Display functions therefore just follow their respective next pointers.
- The sorted flightList array stores the flight number and its pointer, not a duplicate flight. FlightByNumber uses binary search.

### Inserting in a linked list

Suppose the current departure list has times 07:00 → 09:00, and a flight at 08:00 is added. The address of the next pointer after 07:00 is where the new node belongs. First set the new node's nextDeparture to the old 09:00 node; then point the 07:00 node's link at the new 08:00 node. The result is 07:00 → 08:00 → 09:00.

A pointer-to-pointer (FlightType **link) is used so inserting at the head and inserting after another node require the same operation.

### Memory ownership

Each city name and each flight's origin/destination strings are allocated with new[]. Each flight is allocated with new. FreeFlightData deletes through the flight-number array exactly once per flight, releases the strings with delete[], and clears the pointers. Do not delete the same flight through both lists.

## 3. Route algorithms (operations 4–6)

Read task04_reachable_cities.cpp (DFS), task05_shortest_path.cpp (Dijkstra) and task06_find_route.cpp (direct/one-stop routes). Each is a separate operation.

### DFS — operation 4

Each city is a vertex, and a departure is a directed edge to another city. DFS marks the current city visited, follows each outgoing connection, and calls itself for unvisited neighbors. The visited array prevents infinite recursion in cycles such as Lahore → Karachi → Lahore.

DFS does not check departure times; it answers graph reachability only.

### Dijkstra — operation 5

Each scheduled flight is a vertex instead of each city. That way an arrival at 08:30 and an arrival at 16:30 are distinct states with different possible connections.

1. Initialize all distances to infinity (INT_MAX) and predecessors to -1.
2. Every flight that departs from the origin starts with a distance equal to its duration.
3. Select the unvisited flight with the smallest known distance.
4. If it arrives in the desired destination, the best journey is known.
5. Otherwise inspect connecting flights: origin must equal the current destination, and departure must be at least MINLAYOVER minutes after arrival.
6. Compute the new candidate distance. The edge weight is next arrival minus current arrival, so both the layover and the next flight duration are counted.
7. If the candidate is better, update its distance and previous index.
8. Follow previous backwards from the destination, then reverse the sequence of flight numbers.

**Example: Quetta → Karachi → Peshawar**

Flight 901 departs Quetta at 12:00, arrives Karachi 13:15. First distance = 75 minutes. Flight 604 leaves Karachi 14:30, arrives Peshawar 16:30. The layover is 75 minutes, next flight is 120 minutes. Total = 75 + 75 + 120 = 270 minutes (4h 30m). The predecessor chain is 604 ← 901; reverse it to get [901, 604].

ToMinutes converts HHMM before arithmetic; 14:30 − 13:15 is 75 minutes, not 115.

### FindRoute — operation 6

Scan the departure list for the origin. If any direct option exists, return it (or all direct options to the GUI). Otherwise pair every origin departure with every destination arrival. The first arrival city must match the second departure city, and the connection must be at least 30 minutes. No more than two flights per route.

FindRoutes returns a vector of valid route structures; FindRoute stores the first option in the caller's route reference and returns 0, or -1 if unavailable. This is different from Dijkstra: a direct flight takes priority even if a connecting journey could be faster.

## 4. Passenger database (operations 7–10)

Read reservation_database.cpp for shared linked-list storage and task07_make_reservation.cpp through task10_print_passengers.cpp for the operations. The prompts for tasks 7–9 use console_input.h; console_main.cpp only dispatches menu choices.

- A reservation holds the passenger name, trip type, outbound/return RouteType structures and a nextReserve pointer.
- route1 and route2 store dates plus one or two flight numbers per direction, not copies of flight records.
- CreateReservation finds routes automatically. CreateSelectedReservation accepts the GUI's chosen flights but validates them using the same route rules.
- Validate names, dates and return direction/time **before** creating the node.
- MakeReserveNode allocates the record and copies the two strings. InsertReservation walks the sorted list and inserts by last name, then first name.
- ChangeRouteCounts finds each booked flight by binary search and adjusts its shared passenger count.
- PrintSchedule walks the booking list and matches both passenger names. PrintPassengers walks the same list, keeping only records that include the requested flight.
- Deletion redirects the previous link to the removed node's successor, updates the tail if needed, decrements flight counts, and releases both strings and the node.
- Browser bookings additionally have a reference ID and calendar years to preserve the existing GUI. The console uses MMDD.

## 5. GUI (React + CSS)

Read frontend/main.jsx first, then App.jsx and the component files.

- A React component is a function that returns JSX (markup mixed with JavaScript).
- useState stores a changing value such as the currently selected city. Calling its setter triggers a new render.
- onChange receives the latest input; onClick handles interactions; onSubmit handles forms without refreshing the page.
- map converts arrays of database records into cards/table rows; conditional rendering (&& or a ternary) shows the appropriate page or message.
- useRef stores the actual result-panel element for scrolling. useEffect manages notification timers and the Escape key listener, including cleanup.
- CSS class names in JSX refer to selectors in the four style files. Later CSS can override earlier CSS; the numbered imports preserve the original cascade.
- The search mode decides which C++ operation to call. The selected route is passed to the booking modal, and after a successful reservation the GUI reads the updated list from C++.

## 6. Browser bridge and persistence

Read frontend/airline_api.js and backend/webassembly_bridge.cpp.

C++ and JavaScript share WebAssembly linear memory, addressed by byte offsets. writeString encodes text as UTF-8, writes into one of two fixed buffers and adds a null terminator. web_call invokes a numbered operation with up to eight integers. Its result points to a C++ JSON string. JavaScript copies the bytes up to the null terminator and parses them into normal objects.

The bridge command numbers are internal IDs, not menu/task numbers. Do not change one side without changing the other.

| Command ID | Meaning |
| --- | --- |
| 0 | Initialize database |
| 1 | City names |
| 2 | All flights |
| 3 | Valid direct/one-stop routes |
| 4 | Dijkstra shortest path |
| 5 | Selected arrival/departure schedule |
| 6 | DFS reachable cities |
| 7 | All reservations |
| 8 | Create/restore booking |
| 9 | Delete by booking ID |
| 10 | Passengers on flight |

After a booking change, localStorage saves a JSON snapshot of the C++ linked list. Reloading starts a fresh C++ database and replays the saved records through the C++ validator. It does not preserve raw pointer addresses, and there is no separate JavaScript algorithm/database.

## 7. Time complexity

Let C = cities, F = flights, R = reservations, D/A = relevant departure/arrival list sizes.

| Operation | Cost |
| --- | --- |
| City lookup | Average O(1), worst O(C) linear probing |
| Flight number lookup | O(log F) binary search |
| Sorted list insertion | O(D) or O(A) |
| Sorted list display | O(D) or O(A) |
| DFS | O(C + F) graph visits, plus hash lookups |
| Dijkstra | O(F²) time, O(F) auxiliary space |
| FindRoute | O(D) direct scan; O(D × A) if pairing connections |
| List cities | O(C² + F): sort city names and count linked-list entries |
| Task 7: create reservation | O(S + R + log F), where S is route-search cost for requested direction(s) |
| Tasks 8–9: schedule/deletion | O(R + K log F), where K is the number of matching bookings |
| Task 10: list passengers | O(R + log F) |

For the assignment limits (30 cities, 200 flights), simple array-based Dijkstra avoids the additional complexity of a priority queue.

## 8. Suggested reading order for understanding your part

For operations 5 and 6 specifically: airline_database.h → ToMinutes and FlightByNumber in flight_database.cpp → ShortestPath in task05_shortest_path.cpp and FindRoutes in task06_find_route.cpp → console menu cases 5 and 6 → airline_api.js → search() and RouteCard in the frontend.

Try tracing Quetta to Peshawar on paper first. Then use the console and the website to compare the result.
