// Task 05 — Find the shortest-time path using Dijkstra (10 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
#include <climits>
#include <algorithm>
using namespace std;

// ----------------------------------------------------------------------
// Operation 5: Dijkstra's shortest-time path on a flight graph.
//
// Using only a city as a Dijkstra vertex would discard arrival times,
// possibly giving an impossible connection. Instead each scheduled flight
// is a graph vertex. A virtual source connects to all origin departures;
// an edge A -> B exists if B leaves A's arrival city >=30 min later.
// The source edge costs the first flight duration. A transition costs
// (B.arrival - A.arrival), including transit time and the layover.
//
// This computes the minimum elapsed journey time FROM the first departure
// TO the final arrival, with no limit on number of flights. All edge weights
// are positive. O(F^2) Dijkstra is simple and efficient for MAXFLIGHT=200.
// ----------------------------------------------------------------------
vector<int> ShortestPath(const char *startCity, const char *endCity) {
    int start = FindCityIndex(startCity), end = FindCityIndex(endCity);
    if (start == -1 || end == -1 || start == end) return {};

    // Use array indices as flight vertices. distance holds minutes; previous
    // records the preceding flight index so we can reconstruct the itinerary.
    int distance[MAXFLIGHT], previous[MAXFLIGHT];
    bool visited[MAXFLIGHT] = {};
    for (int i = 0; i < flightCount; ++i) {
        distance[i] = INT_MAX;       // not reachable yet
        previous[i] = -1;           // predecessor in the best path
        FlightType *f = flightList[i].flight;
        // Imagine a virtual start vertex with one edge to each origin departure.
        // Initial cost is just the duration of that first flight.
        if (SameCity(f->startCity, startCity))
            distance[i] = ToMinutes(f->timeArrival) - ToMinutes(f->timeDepart);
    }

    int goal = -1;
    for (int step = 0; step < flightCount; ++step) {
        // Find the unvisited flight with smallest known distance.
        int u = -1;
        for (int i = 0; i < flightCount; ++i)
            if (!visited[i] && distance[i] != INT_MAX &&
                (u == -1 || distance[i] < distance[u])) u = i;
        // No remaining reachable flight: all further distances are infinity.
        if (u == -1) break;
        // Dijkstra finalizes the smallest tentative cost because all edges are positive.
        visited[u] = true;
        FlightType *a = flightList[u].flight;
        if (SameCity(a->endCity, endCity)) {
            goal = u;               // first destination removed is optimal
            break;
        }

        // Relax feasible connecting flights.
        for (int v = 0; v < flightCount; ++v) {
            if (visited[v]) continue;
            FlightType *b = flightList[v].flight;
            if (!SameCity(a->endCity, b->startCity)) continue;
            // Compare minutes rather than HHMM integers. Reject connections below 30 min.
            int gap = ToMinutes(b->timeDepart) - ToMinutes(a->timeArrival);
            if (gap < MINLAYOVER) continue;
            // This edge cost includes both time waiting and flying the next leg.
            int weight = ToMinutes(b->timeArrival) - ToMinutes(a->timeArrival);
            // Relaxation: replace the old best path only when this new one is shorter.
            if (distance[u] + weight < distance[v]) {
                distance[v] = distance[u] + weight;
                previous[v] = u;
            }
        }
    }
    vector<int> path;
    // Walk backward through predecessors, then reverse to get travel order.
    for (int i = goal; i != -1; i = previous[i])
        path.push_back(flightList[i].FlightNo);
    // Following previous[] gave destination-to-origin order; reverse it.
    reverse(path.begin(), path.end());
    return path;
}

void DisplayShortestPath(const char *startCity, const char *endCity) {
    vector<int> path = ShortestPath(startCity, endCity);
    if (path.empty()) {
        cout << "No valid shortest path found.\n";
        return;
    }
    // Look up flight records to convert the flight-number path into a city sequence.
    FlightType *first = FlightByNumber(path.front());
    FlightType *last = FlightByNumber(path.back());
    cout << "Shortest path: " << first->startCity;
    for (int no : path) cout << " -> " << FlightByNumber(no)->endCity;
    int minutes = ToMinutes(last->timeArrival) - ToMinutes(first->timeDepart);
    cout << "\nJourney time: " << minutes / 60 << "h " << minutes % 60
         << "m (including layovers)\n";
    PrintFlightTableHeader();
    for (int no : path) DisplayFlightInfo(FlightByNumber(no));
}
