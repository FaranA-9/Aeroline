// Task 02 — Display departures sorted by departure time (10 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
using namespace std;

/* CityDepartureList -> head of the (already sorted) departure list */
FlightType *CityDepartureList(const char *cityName)
{
    int i = FindCityIndex(cityName);
    if (i == -1) return NULL;
    return cityList[i].nextDeparture;
}

/* DisplayDepartureList -> show departures for a city in order of time */
void DisplayDepartureList(const char *cityName)
{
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

    PrintFlightTableHeader();
    while (p != NULL) {              // list is kept sorted
        DisplayFlightInfo(p);
        p = p->nextDeparture;
    }
}
