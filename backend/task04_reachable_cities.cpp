// List all reachable cities using DFS.

#include "airline_database.h"
#include <iostream>
using namespace std;

// DFS follows outgoing flights to find connected cities regardless of the timetable.
void DFS(int index, bool visited[]) {
    if (index < 0 || index >= MAXCITY || !cityList[index].cityName || visited[index])
        return;
    // Mark before recursing, otherwise a return flight could create infinite recursion.
    visited[index] = true;
    // Explore each destination fully before trying the next departure.
    for (FlightType *p = cityList[index].nextDeparture; p; p = p->nextDeparture) {
        int next = FindCityIndex(p->endCity);
        if (next != -1 && !visited[next])
            DFS(next, visited);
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
    // DFS marks the origin too, so skip it when listing other cities.
    for (int i = 0; i < MAXCITY; ++i)
        if (i != start && visited[i]) {
            cout << "  " << cityList[i].cityName << "\n";
            found = true;
        }
    if (!found)
        cout << "  No other city is reachable.\n";
}
