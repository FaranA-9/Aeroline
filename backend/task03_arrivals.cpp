// Display arrivals sorted by arrival time.

#include "airline_database.h"
#include <iostream>
using namespace std;

// The arrival head points to the earliest incoming flight for this city.
FlightType *CityArrivalList(const char *cityName) {
    int index = FindCityIndex(cityName);
    return index == -1 ? nullptr : cityList[index].nextArrival;
}

// Check the city first so an empty schedule gets its own message.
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
    // Follow arrival links to stay in time order at the same destination.
    PrintFlightTableHeader();
    while (p) {
        DisplayFlightInfo(p);
        p = p->nextArrival;
    }
}
