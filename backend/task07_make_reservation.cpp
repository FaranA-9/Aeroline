// Make a passenger reservation.

#include "airline_database.h"
#include <iostream>
#include "console_input.h"
#include <cctype>
using namespace std;

// Extract the month and day from MMDD before checking the calendar limits.
bool ValidDate(int day, int year) {
    int month = day / 100, date = day % 100;
    if (month < 1 || month > 12 || date < 1 || year < 0)
        return false;
    // Array positions 0–11 correspond to January–December.
    int limits[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    // Year zero means the console supplied no year, so February 29 is allowed.
    if (year == 0 || (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
        limits[1] = 29;
    return date <= limits[month - 1];
}

// Require at least one visible, non-space character in each name.
static bool NonblankName(const char *name) {
    if (!name)
        return false;
    for (; *name; ++name)
        if (!isspace((unsigned char)*name))
            return true;
    return false;
}

// Recompute valid options so a saved or selected pair must still be bookable.
static bool ValidSelectedRoute(int f1, int f2, RouteType &route) {
    FlightType *a = FlightByNumber(f1);
    FlightType *b = f2 ? FlightByNumber(f2) : nullptr;
    if (!a || (f2 && !b))
        return false;
    const char *destination = b ? b->endCity : a->endCity;
    for (const RouteType &option : FindRoutes(a->startCity, destination)) {
        if (option.FlightNo1 == f1 && option.FlightNo2 == f2) {
            route = option;
            return true;
        }
    }
    return false;
}

ReservationType *CreateSelectedReservation(const char *firstName, const char *lastName,
                                           int tripType, int departDate, int returnDate,
                                           int flight1, int flight2, int return1, int return2,
                                           int restoredId) {
    // Validate everything before modifying the linked list or passenger totals.
    if (!NonblankName(firstName) || !NonblankName(lastName) ||
        (tripType != ONEWAY && tripType != ROUNDTRIP))
        return nullptr;
    if (!ValidDate(departDate % 10000, departDate / 10000))
        return nullptr;

    // Split YYYYMMDD into year and MMDD; console inputs have year zero.
    RouteType r1 = {}, r2 = {};
    if (!ValidSelectedRoute(flight1, flight2, r1))
        return nullptr;
    r1.Day = departDate % 10000;

    if (tripType == ROUNDTRIP) {
        if (!ValidDate(returnDate % 10000, returnDate / 10000) || returnDate < departDate ||
            !ValidSelectedRoute(return1, return2, r2))
            return nullptr;
        // Use the second leg as the endpoint only when that direction has a connection.
        FlightType *outFirst = FlightByNumber(flight1);
        FlightType *outLast = FlightByNumber(flight2 ? flight2 : flight1);
        FlightType *backFirst = FlightByNumber(return1);
        FlightType *backLast = FlightByNumber(return2 ? return2 : return1);
        // Return journey must reverse the origin/destination.
        if (!SameCity(outLast->endCity, backFirst->startCity) ||
            !SameCity(outFirst->startCity, backLast->endCity))
            return nullptr;
        // On the same day, the return cannot leave before the passenger arrives.
        if (returnDate == departDate &&
            ToMinutes(backFirst->timeDepart) < ToMinutes(outLast->timeArrival))
            return nullptr;
        r2.Day = returnDate % 10000;
    }

    // A restored browser booking keeps its original reference. No duplicates.
    if (restoredId > 0)
        for (ReservationType *p = reserveHead; p; p = p->nextReserve)
            if (p->id == restoredId)
                return nullptr;

    ReservationType *r = MakeReserveNode(firstName, lastName, tripType, r1, r2);
    r->outboundYear = departDate / 10000;
    r->returnYear = tripType == ROUNDTRIP ? returnDate / 10000 : 0;
    RestoreReservationId(r, restoredId);
    // Commit the booking only after every validation succeeds.
    InsertReservation(r);
    ChangeRouteCounts(r1, 1);
    if (tripType == ROUNDTRIP)
        ChangeRouteCounts(r2, 1);
    return r;
}

// Console bookings choose flights automatically and reuse the same validation as the web form.
ReservationType *CreateReservation(const char *firstName, const char *lastName, int tripType,
                                   const char *from, const char *to, int departDate,
                                   int returnDate) {
    // FindRoute writes the selected itinerary into its reference argument.
    RouteType out = {}, back = {};
    if (FindRoute(from, to, out) != 0)
        return nullptr;
    if (tripType == ROUNDTRIP) {
        if (FindRoute(to, from, back) != 0)
            return nullptr;
        if (returnDate == departDate) {
            FlightType *arr = FlightByNumber(out.nHops == 2 ? out.FlightNo2 : out.FlightNo1);
            // Try the reverse options in order until one leaves after the outbound arrival.
            bool valid = false;
            for (const RouteType &candidate : FindRoutes(to, from)) {
                if (ToMinutes(FlightByNumber(candidate.FlightNo1)->timeDepart) >=
                    ToMinutes(arr->timeArrival)) {
                    back = candidate;
                    valid = true;
                    break;
                }
            }
            if (!valid)
                return nullptr;
        }
    }
    return CreateSelectedReservation(firstName, lastName, tripType, departDate, returnDate,
                                     out.FlightNo1, out.FlightNo2, back.FlightNo1, back.FlightNo2);
}

// Operation 7: collect passenger info, call the backend, display the result.
void MakeReservation() {
    string first = Ask("First name: ");
    string last = Ask("Last name: ");
    string from = Ask("Departure city: ");
    string to = Ask("Destination city: ");
    int trip = AskNumber("Trip type (1 = one way, 0 = round trip): ");
    if (trip != ONEWAY && trip != ROUNDTRIP) {
        cout << "Invalid trip type.\n";
        return;
    }
    int day = AskNumber("Departure date (MMDD, e.g. 1225): ");
    int back = trip == ROUNDTRIP ? AskNumber("Return date (MMDD): ") : 0;
    // Backend validates dates, finds valid itineraries and updates flight counts.
    // c_str() supplies the null-terminated character arrays expected by the backend.
    ReservationType *r =
        CreateReservation(first.c_str(), last.c_str(), trip, from.c_str(), to.c_str(), day, back);
    if (!r)
        cout << "Reservation unsuccessful. Check names, dates and available routes.\n";
    else {
        cout << "Reservation created successfully.\n";
        PrintReservation(r);
    }
}
