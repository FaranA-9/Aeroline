// Print a passenger reservation schedule.

#include "airline_database.h"
#include <iostream>
#include "console_input.h"
using namespace std;

// Insert a leading zero into single-digit months and days for display.
static string DateText(int day, int year) {
    string m = to_string(day / 100), d = to_string(day % 100);
    if (m.size() == 1)
        m = "0" + m;
    if (d.size() == 1)
        d = "0" + d;
    return (year ? to_string(year) + "-" : "") + m + "-" + d;
}

// Print the outbound itinerary first and include the return only for round trips.
void PrintReservation(ReservationType *r) {
    if (!r)
        return;
    cout << "\nPassenger: " << r->firstName << ' ' << r->lastName << "\nBooking: AL-" << r->id
         << "\n"
         << (r->tripType == ROUNDTRIP ? "Round trip" : "One way")
         << "\nOutbound: " << DateText(r->route1.Day, r->outboundYear) << "\n";
    printRoute(0, r->route1);
    if (r->tripType == ROUNDTRIP) {
        cout << "Return: " << DateText(r->route2.Day, r->returnYear) << "\n";
        printRoute(0, r->route2);
    }
}

// Follow the reservation links to print every booking in passenger order.
void PrintAllReservations() {
    if (!reserveHead)
        cout << "No reservations.\n";
    for (ReservationType *r = reserveHead; r; r = r->nextReserve)
        PrintReservation(r);
}

// Operation 8: search the sorted reservation list by first and last name.
void PrintSchedule() {
    string first = Ask("First name: ");
    string last = Ask("Last name: ");
    bool found = false;
    // Keep scanning after a match because one passenger can have several bookings.
    for (ReservationType *r = reserveHead; r; r = r->nextReserve) {
        if (SameCity(r->firstName, first.c_str()) && SameCity(r->lastName, last.c_str())) {
            PrintReservation(r);
            found = true;
        }
    }
    if (!found)
        cout << "No reservations found for this passenger.\n";
}
