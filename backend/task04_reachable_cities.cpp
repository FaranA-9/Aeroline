// Task 04 — List all reachable cities using DFS (10 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
using namespace std;

// ----------------------------------------------------------------------
// Operation 4: recursive DFS (directed graph).
// A city is a vertex, and its departures are outgoing graph edges.
// DFS answers reachability, not whether a same-day itinerary is possible.
// ----------------------------------------------------------------------
void DFS(int index, bool visited[]) {
    if (index < 0 || index >= MAXCITY || !cityList[index].cityName || visited[index])
        return;
    // Mark before recursing, otherwise a return flight could create infinite recursion.
    visited[index] = true;
    for (FlightType *p = cityList[index].nextDeparture; p; p = p->nextDeparture) {
        int next = FindCityIndex(p->endCity);
        if (next != -1 && !visited[next])
            DFS(next, visited);  // visited prevents loops in the graph
    }
}

void DisplayCitiesFrom(const char *startCity) {
    int start = FindCityIndex(startCity);
    if (start == -1) {
        cout << "Unknown departure city.\n";
        return;
    }
    // All false initially. DFS fills this array with the cities it discovers.
    bool visited[MAXCITY] = {};
    DFS(start, visited);
    cout << "Cities reachable from " << cityList[start].cityName << ":\n";
    bool found = false;
    for (int i = 0; i < MAXCITY; ++i)
        if (i != start && visited[i]) {
            cout << "  " << cityList[i].cityName << "\n";
            found = true;
        }
    if (!found) cout << "  No other city is reachable.\n";
}
