// Task 03 — Display arrivals sorted by arrival time (10 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
using namespace std;

FlightType *CityArrivalList(const char *cityName) {
    int index = FindCityIndex(cityName);
    return index == -1 ? nullptr : cityList[index].nextArrival;
}

void DisplayArrivalList(const char *cityName) {
    int index = FindCityIndex(cityName);
    if (index == -1) {
        cout << "City not serviced by the airline.\n";
        return;
    }
    cout << "\n ARRIVALS TO " << cityList[index].cityName << "\n";
    FlightType *p = CityArrivalList(cityName);
    if (!p) {
        cout << "No arrivals.\n";
        return;
    }
    PrintFlightTableHeader();
    while (p) {
        DisplayFlightInfo(p);
        p = p->nextArrival;  // sorted on insertion, so no sorting needed here
    }
}
