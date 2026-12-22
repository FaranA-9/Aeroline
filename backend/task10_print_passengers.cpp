// List passengers in last-name order.

#include "airline_database.h"
#include <iostream>
using namespace std;

// A passenger can board this flight on either part of a connecting journey.
bool ReservationIncludesFlight(const ReservationType *r, int no) {
    if (!r)
        return false;
    // Check both outbound legs and (only for round trips) the return legs.
    return r->route1.FlightNo1 == no || r->route1.FlightNo2 == no ||
           (r->tripType == ROUNDTRIP && (r->route2.FlightNo1 == no || r->route2.FlightNo2 == no));
}

void PrintPassengers(int flightNo) {
    // Check the number first to distinguish a missing flight from an empty passenger list.
    if (!FlightByNumber(flightNo)) {
        cout << "Flight not found.\n";
        return;
    }
    cout << "Passengers on flight " << flightNo << " (last-name order):\n";
    // Traverse the alphabetical list; filtering preserves its existing order.
    bool found = false;
    for (ReservationType *r = reserveHead; r; r = r->nextReserve) {
        if (ReservationIncludesFlight(r, flightNo)) {
            cout << "  " << r->lastName << ", " << r->firstName << "\n";
            found = true;
        }
    }
    if (!found)
        cout << "  No passengers.\n";
}
