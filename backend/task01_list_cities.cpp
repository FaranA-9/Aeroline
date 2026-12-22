// Task 01 — Show all cities served by the airline (5 marks).
// Corresponds to the same task number in the EE222 project brief and console menu.
#include "airline_database.h"
#include <iostream>
#include <iomanip>
#include <cstring>
using namespace std;

void DisplayAllCities()
{
    /* 1. Collect the used slots of the hash table */
    int idx[MAXCITY];
    int n = 0;
    for (int i = 0; i < MAXCITY; i++)
        if (cityList[i].cityName != NULL)
            idx[n++] = i;

    if (n == 0) {
        cout << "\nNo cities in the database.\n";
        return;
    }

    /* 2. Hash order looks random, so sort the indices by city name
          (insertion sort - n is at most 30) */
    for (int a = 1; a < n; a++) {
        int key = idx[a];
        int b = a - 1;
        while (b >= 0 && strcmp(cityList[idx[b]].cityName, cityList[key].cityName) > 0) {
            idx[b + 1] = idx[b];
            b--;
        }
        idx[b + 1] = key;
    }

    /* 3. Print the table */
    cout << "\n  CITIES SERVICED BY THE AIRLINE\n";
    cout << "  " << string(46, '=') << "\n";
    cout << "  " << left << setw(6) << "No." << setw(16) << "City"
         << setw(13) << "Departures" << "Arrivals\n";
    cout << "  " << string(46, '-') << "\n";
    for (int k = 0; k < n; k++) {
        CityListType &c = cityList[idx[k]];
        cout << "  " << left << setw(6) << (k + 1)
             << setw(16) << c.cityName
             << setw(13) << CountDepartures(c.nextDeparture)
             << CountArrivals(c.nextArrival) << "\n";
    }
    cout << "  " << string(46, '-') << "\n";
    cout << "  Total cities: " << n << "\n";
}
