// Delete a passenger reservation.

#include "airline_database.h"
#include <iostream>
#include "console_input.h"
using namespace std;

// The link holds the address of the pointer that leads to the current booking.
int DeleteReservationByName(const char *firstName, const char *lastName) {
    int removed = 0;
    ReservationType **link = &reserveHead;
    // Remove all reservations matching the requested passenger name.
    while (*link) {
        if (CompareNames((*link)->firstName, firstName) == 0 &&
            CompareNames((*link)->lastName, lastName) == 0) {
            RemoveReservation(link);
            ++removed;
            // After deletion the same link already points at the next record.
            // Only advance the link if we did not remove the current node.
        } else
            link = &(*link)->nextReserve;
    }
    return removed;
}

// A booking reference identifies one record, so stop after the first match.
bool DeleteReservationById(int id) {
    ReservationType **link = &reserveHead;
    while (*link) {
        if ((*link)->id == id) {
            RemoveReservation(link);
            return true;
        }
        link = &(*link)->nextReserve;
    }
    return false;
}

// Operation 9: delete all reservations matching the passenger's exact name.
void DeleteReserve() {
    string first = Ask("First name: ");
    string last = Ask("Last name: ");
    int count = DeleteReservationByName(first.c_str(), last.c_str());
    if (count)
        cout << count << " reservation(s) deleted.\n";
    else
        cout << "No matching reservations found.\n";
}
