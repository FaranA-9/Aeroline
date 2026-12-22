// Task 06 — Find a direct or valid one-stop route (10 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
using namespace std;

// ----------------------------------------------------------------------
// Operation 6: FindRoute. This is NOT the same as shortest path.
// Per the PDF, choose a direct flight if there is one. Otherwise compare
// the source departure list with the destination arrival list, accepting
// one intermediate city and a minimum connection time of 30 minutes.
// ----------------------------------------------------------------------
vector<RouteType> FindRoutes(const char *startCity, const char *endCity) {
    vector<RouteType> routes;
    if (FindCityIndex(startCity) == -1 || FindCityIndex(endCity) == -1 ||
        SameCity(startCity, endCity)) return routes;

    // Scan the origin's already sorted departure list for a direct connection first.
    FlightType *departures = CityDepartureList(startCity);
    for (FlightType *p = departures; p; p = p->nextDeparture)
        if (SameCity(p->endCity, endCity))
            routes.push_back({0, 1, p->FlightNo, 0});

    // Direct flights take priority, even if a connection also exists.
    if (!routes.empty()) return routes;

    // If no direct flight exists, pair an origin departure with a destination arrival.
    FlightType *arrivals = CityArrivalList(endCity);
    for (FlightType *p = departures; p; p = p->nextDeparture) {
        for (FlightType *q = arrivals; q; q = q->nextArrival) {
            // The connecting airport must match, then check the time gap.
            if (!SameCity(p->endCity, q->startCity)) continue;
            int wait = ToMinutes(q->timeDepart) - ToMinutes(p->timeArrival);
            if (wait >= MINLAYOVER)
                routes.push_back({0, 2, p->FlightNo, q->FlightNo});
        }
    }
    return routes;
}

int FindRoute(const char *startCity, const char *endCity, RouteType &route) {
    // The GUI can show all valid options, but the console needs only one.
    vector<RouteType> options = FindRoutes(startCity, endCity);
    route = {};
    if (options.empty()) return -1;
    route = options.front(); // the assignment permits any valid option
    return 0;
}

// Alias retained because the supplied project uses both spellings.
int findRoute(const char *startCity, const char *endCity, RouteType &route) {
    return FindRoute(startCity, endCity, route);
}

void printRoute(int ifExists, RouteType route) {
    if (ifExists != 0) {
        cout << "No direct or valid one-stop route exists.\n";
        return;
    }
    FlightType *first = FlightByNumber(route.FlightNo1);
    if (!first) return;
    PrintFlightTableHeader();
    DisplayFlightInfo(first);
    // A two-leg route has a second flight and a layover to display.
    if (route.nHops == 2) {
        FlightType *second = FlightByNumber(route.FlightNo2);
        if (!second) return;
        DisplayFlightInfo(second);
        cout << "Layover in " << first->endCity << ": "
             << ToMinutes(second->timeDepart) - ToMinutes(first->timeArrival)
             << " minutes\n";
    }
}
