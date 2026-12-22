// Shared passenger database: owns the sorted reservation list and its nodes.
#include "airline_database.h"
#include <iostream>
#include <cstring>
#include <cctype>
using namespace std;

// The reservation list owns passenger nodes; IDs are assigned sequentially.
ReservationType *reserveHead = nullptr;
ReservationType *reserveTail = nullptr;
static int nextReservationId = 1;

// ----------------------------------------------------------------------
// Passenger database: sorted singly linked list. We allocate one reservation
// node plus two C-style strings, as the project asks. The list is kept sorted
// by last name, then first name, so printing passengers needs no extra sort.
// ----------------------------------------------------------------------

// Compare names without treating uppercase and lowercase as different names.
// Return a negative value if a comes first, zero if equal, positive otherwise.
int CompareNames(const char *a, const char *b) {
    while (*a && *b) {
        int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
        if (x != y) return x - y;
        ++a; ++b;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static char *CopyString(const char *text) {
    // Own the string independently of the console input or WebAssembly input buffer.
    char *copy = new char[strlen(text) + 1];
    strcpy(copy, text);
    return copy;
}

ReservationType *MakeReserveNode(const char *firstName, const char *lastName,
                                int tripType, RouteType route1, RouteType route2) {
    // {} clears unused fields (such as return route fields for a one-way trip).
    ReservationType *r = new ReservationType{};
    r->firstName = CopyString(firstName);
    r->lastName = CopyString(lastName);
    r->tripType = tripType;
    r->route1 = route1;
    r->route2 = route2;
    r->nextReserve = nullptr;
    r->id = nextReservationId++;
    return r;
}

// The linked list never needs re-sorting: walk to the correct insertion spot.
void InsertReservation(ReservationType *r) {
    // A pointer to the head/next link allows insertion before any existing node.
    ReservationType **link = &reserveHead;
    while (*link) {
        int byLast = CompareNames((*link)->lastName, r->lastName);
        int byFirst = CompareNames((*link)->firstName, r->firstName);
        // Sort primarily by surname, using first name only to break ties.
        if (byLast > 0 || (byLast == 0 && byFirst > 0)) break;
        link = &(*link)->nextReserve;
    }
    r->nextReserve = *link;
    *link = r;
    // The new node is the tail only if no node follows it.
    if (!r->nextReserve) reserveTail = r;
}

// Increment/decrement each booked leg exactly once per trip direction.
void ChangeRouteCounts(const RouteType &route, int change) {
    // FlightByNumber returns the shared flight node, not a copy.
    if (route.nHops >= 1) {
        FlightType *a = FlightByNumber(route.FlightNo1);
        if (a) a->noOfPassengers += change;
    }
    if (route.nHops == 2) {
        FlightType *b = FlightByNumber(route.FlightNo2);
        if (b) b->noOfPassengers += change;
    }
}

// When replaying a saved booking, preserve its ID and advance the allocator.
void RestoreReservationId(ReservationType *r, int restoredId) {
    if (restoredId > 0) {
        r->id = restoredId;
        if (nextReservationId <= restoredId) nextReservationId = restoredId + 1;
    }
}

// Unlink a node, update tail, then free its strings and the node itself.
void RemoveReservation(ReservationType **link) {
    ReservationType *r = *link;
    // Bypass the removed node while retaining its address for cleanup below.
    *link = r->nextReserve;
    // If the old tail was removed, locate the new last node (or nullptr if empty).
    if (reserveTail == r) {
        reserveTail = reserveHead;
        while (reserveTail && reserveTail->nextReserve)
            reserveTail = reserveTail->nextReserve;
    }
    ChangeRouteCounts(r->route1, -1);
    if (r->tripType == ROUNDTRIP) ChangeRouteCounts(r->route2, -1);
    // new[] pairs with delete[]; new for a single node pairs with delete.
    delete[] r->firstName;
    delete[] r->lastName;
    delete r;
}

// Free the passenger list before freeing flights (counts refer to flight nodes).
void FreeReservations() {
    while (reserveHead) RemoveReservation(&reserveHead);
    reserveTail = nullptr;
    nextReservationId = 1;
}
