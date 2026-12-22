// Show all cities served by the airline.

#include "airline_database.h"
#include <iostream>
#include <iomanip>
#include <cstring>
using namespace std;

void DisplayAllCities() {
    // Collect occupied slot numbers so sorting leaves the hash table intact.
    int idx[MAXCITY];
    int n = 0;
    for (int i = 0; i < MAXCITY; i++)
        if (cityList[i].cityName != NULL)
            idx[n++] = i;

    if (n == 0) {
        cout << "\nNo cities in the database.\n";
        return;
    }

    // Insertion sort shifts later names right until the current city fits.
    for (int a = 1; a < n; a++) {
        int key = idx[a];
        int b = a - 1;
        while (b >= 0 && strcmp(cityList[idx[b]].cityName, cityList[key].cityName) > 0) {
            idx[b + 1] = idx[b];
            b--;
        }
        idx[b + 1] = key;
    }

    // Follow the sorted indices to print each city with its two flight counts.
    cout << "\n  CITIES SERVICED BY THE AIRLINE\n";
    cout << "  " << string(46, '=') << "\n";
    cout << "  " << left << setw(6) << "No." << setw(16) << "City" << setw(13) << "Departures"
         << "Arrivals\n";
    cout << "  " << string(46, '-') << "\n";
    for (int k = 0; k < n; k++) {
        CityListType &c = cityList[idx[k]];
        cout << "  " << left << setw(6) << (k + 1) << setw(16) << c.cityName << setw(13)
             << CountDepartures(c.nextDeparture) << CountArrivals(c.nextArrival) << "\n";
    }
    cout << "  " << string(46, '-') << "\n";
    cout << "  Total cities: " << n << "\n";
}
