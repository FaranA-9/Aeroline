// Display departures sorted by departure time.

#include "airline_database.h"
#include <iostream>
using namespace std;

// A city lookup gives the first flight in departure order.
FlightType *CityDepartureList(const char *cityName) {
    int i = FindCityIndex(cityName);
    if (i == -1)
        return NULL;
    return cityList[i].nextDeparture;
}

// Distinguish an unknown city from a served city with no outbound flights.
void DisplayDepartureList(const char *cityName) {
    int i = FindCityIndex(cityName);
    if (i == -1) {
        cout << "\n\"" << cityName << "\" is not serviced by the airline.\n";
        return;
    }

    FlightType *p = CityDepartureList(cityName);
    cout << "\n  DEPARTURES FROM " << cityList[i].cityName << "\n";
    if (p == NULL) {
        cout << "  No flights depart from this city.\n";
        return;
    }

    // Insertion already sorted the list, so each step gives the next departure.
    PrintFlightTableHeader();
    while (p != NULL) {
        DisplayFlightInfo(p);
        p = p->nextDeparture;
    }
}
