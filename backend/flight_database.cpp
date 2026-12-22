// Shared flight database for all ten tasks.
// Contains the original timetable, hash table, sorted lists and binary search.
// The flight setup and tasks 1–2 retain the approach adapted from Fatima’s code.
#include "airline_database.h"
#include <iostream>
#include <iomanip>
#include <cstring>
#include <cctype>
#include <climits>
#include <algorithm>
using namespace std;

// Global arrays are zero-initialized: unused pointers start as nullptr.
// cityList is the hash table, while flightList is the sorted flight-number index.
CityListType cityList[MAXCITY] = {};
FlightNumberListType flightList[MAXFLIGHT] = {};
int flightCount = 0;

// Turn HHMM into minutes before doing arithmetic: 09:10 - 08:45 = 25 min,
// NOT 910 - 845 = 65. Return -1 for an invalid clock time.
int ToMinutes(int hhmm) {
    if (hhmm < 0 || hhmm / 100 >= 24 || hhmm % 100 >= 60) return -1;
    return (hhmm / 100) * 60 + hhmm % 100;
}

// Sorted flight-number array allows O(log F) binary search.
FlightType *FlightByNumber(int flightNo) {
    // lo and hi bound the remaining search range. Each comparison halves it.
    int lo = 0, hi = flightCount - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (flightList[mid].FlightNo == flightNo) return flightList[mid].flight;
        if (flightList[mid].FlightNo < flightNo) lo = mid + 1;
        else hi = mid - 1;
    }
    return nullptr;
}

/* Case-insensitive comparison so "lahore" finds "Lahore". */
bool SameCity(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
        a++; b++;
    }
    return *a == *b;
}

// Printing hhmm as hh:mm 
string FormatTime(int hhmm)
{
    int h = hhmm / 100, m = hhmm % 100;
    string s;
    s += char('0' + h / 10); 
    s += char('0' + h % 10);
    s += ':';
    s += char('0' + m / 10);
    s += char('0' + m % 10);
    return s;
}
/*                    HASH TABLE OF CITIES (cityList)                 */

// Hash: sum of (lower-case) characters mod MAXCITY 
int Hash(const char *cityName)
{
    // Lowercase before adding character codes so differently capitalized names hash alike.
    unsigned int sum = 0;
    for (int k = 0; cityName[k] != '\0'; k++)
        sum += tolower((unsigned char)cityName[k]);
    return sum % MAXCITY;
}

// Returning the index of a city in cityList, or -1 if it is not there. using linear probing
int FindCityIndex(const char *cityName)
{
    if (!cityName || !*cityName) return -1;
    int i, iSave;
    // Start at the hashed slot; advance one slot if another city occupies it.
    iSave = i = Hash(cityName);
    while (cityList[i].cityName != NULL) {
        if (SameCity(cityName, cityList[i].cityName))
            return i;
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return -1;            // looping all the way round
    }
    return -1;
}

// Returning the index of a city, adding it to the table if it is new.
int GetOrAddCity(const char *cityName)
{
    if (!cityName || !*cityName) return -1;
    int i, iSave;
    iSave = i = Hash(cityName);
    while (cityList[i].cityName != NULL) {
        if (SameCity(cityName, cityList[i].cityName))
            return i; // already exists
        i = (i + 1) % MAXCITY;
        if (i == iSave)
            return -1; // table full
    }
    /* empty slot found -> new city */
    // Allocate one extra character for the terminating null byte. Copy the name
    // rather than storing a pointer to caller-owned memory.
    cityList[i].cityName = new char[strlen(cityName) + 1];
    strcpy(cityList[i].cityName, cityName);
    cityList[i].nextDeparture = NULL;
    cityList[i].nextArrival = NULL;
    return i;
}

// Initialising every slot to unused
void InitCityList()
{
    for (int i = 0; i < MAXCITY; i++) {
        cityList[i].cityName = NULL;
        cityList[i].nextDeparture = NULL;
        cityList[i].nextArrival = NULL;
    }
}


// FLIGHT NODES

FlightType *MakeFlightNode(int FlightNo, const char *startCity, int timeDepart,
                           const char *endCity, int timeArrival)
{
    // new allocates a persistent flight node on the heap. It stays alive until FreeFlightData.
    FlightType *f = new FlightType;
    f->FlightNo = FlightNo;

    f->startCity = new char[strlen(startCity) + 1];
    strcpy(f->startCity, startCity);

    f->endCity = new char[strlen(endCity) + 1];
    strcpy(f->endCity, endCity);

    f->timeDepart = timeDepart;
    f->timeArrival = timeArrival;
    f->noOfPassengers = 0;
    // Both links are empty until the node is inserted into the two lists.
    f->nextDeparture = NULL;
    f->nextArrival = NULL;
    return f;
}

// Insert into a city's departure list, keeping it sorted by timeDepart 
void InsertDeparture(int cityIdx, FlightType *f)
{
    // link points to a pointer (the head or a previous node's nextDeparture).
    // This makes insertion at the head and in the middle use the same code.
    FlightType **link = &cityList[cityIdx].nextDeparture;
    while (*link != NULL && (*link)->timeDepart <= f->timeDepart)
        link = &(*link)->nextDeparture;
    // Connect the new node to the old successor, then redirect the preceding link.
    f->nextDeparture = *link;
    *link = f;
}

/* Insert into a city's arrival list, keeping it sorted by timeArrival */
void InsertArrival(int cityIdx, FlightType *f)
{
    // Same insertion strategy, but follow the second link and compare arrival times.
    FlightType **link = &cityList[cityIdx].nextArrival;
    while (*link != NULL && (*link)->timeArrival <= f->timeArrival)
        link = &(*link)->nextArrival;
    f->nextArrival = *link;
    *link = f;
}

/* Insert into flightList[], keeping it sorted by FlightNo (insertion-sort step) */
bool InsertFlightNumber(FlightType *f)
{
    if (!f || flightCount >= MAXFLIGHT || FlightByNumber(f->FlightNo)) return false;
    // Move larger flight numbers one place right to open a position for this flight.
    int j = flightCount - 1;
    while (j >= 0 && flightList[j].FlightNo > f->FlightNo) {
        flightList[j + 1] = flightList[j];   /* shift right */
        j--;
    }
    flightList[j + 1].FlightNo = f->FlightNo;
    flightList[j + 1].flight = f;
    flightCount++;
    return true;
}

/* AddFlight -> create a flight and link it into all three structures:
   1. departure list of startCity, 2. arrival list of endCity, 3. flightList */
FlightType *AddFlight(int FlightNo, const char *startCity, int timeDepart,
                      const char *endCity, int timeArrival)
{
    // Check limits BEFORE linking a node. This avoids a flight that exists
    // in the departure/arrival lists but not in the flight-number array.
    if (flightCount >= MAXFLIGHT || FlightByNumber(FlightNo) != nullptr)
        return nullptr;
    // The provided database uses flights that depart and arrive on the same day.
    if (!startCity || !endCity || !*startCity || !*endCity ||
        SameCity(startCity, endCity) || ToMinutes(timeDepart) < 0 ||
        ToMinutes(timeArrival) <= ToMinutes(timeDepart))
        return nullptr;

    // Make sure there is room for both city names before inserting either.
    int empty = 0;
    for (int i = 0; i < MAXCITY; ++i)
        if (!cityList[i].cityName) ++empty;
    int needed = (FindCityIndex(startCity) == -1) + (FindCityIndex(endCity) == -1);
    if (needed > empty) return nullptr;

    int s = GetOrAddCity(startCity);
    int e = GetOrAddCity(endCity);
    FlightType *f = MakeFlightNode(FlightNo, cityList[s].cityName, timeDepart,
                                   cityList[e].cityName, timeArrival);
    // All three indexes point to f, so a passenger count change is visible everywhere.
    InsertFlightNumber(f);
    InsertDeparture(s, f);
    InsertArrival(e, f);
    return f;
}

/* ReadFlightData -> build the flight database from scratch.
   Flights are deliberately NOT given in time order, to prove the lists sort themselves. */
void ReadFlightData()
{
    // Clear old data first, so re-initializing is safe.
    FreeReservations();
    FreeFlightData();
    InitCityList();
    flightCount = 0;

    // TIMETABLE: AddFlight(number, origin, HHMM departure, destination, HHMM arrival).
    // Edit these rows to change the course dataset; keep unique flight numbers.
    AddFlight(333, "Lahore",     900,  "Quetta",     1045);
    AddFlight(111, "Lahore",     700,  "Karachi",     830);
    AddFlight(222, "Lahore",     800,  "Peshawar",    845);
    AddFlight(444, "Lahore",    1730,  "Islamabad",  1820);
    AddFlight(555, "Lahore",    1300,  "Multan",     1400);

    AddFlight(601, "Karachi",   1015,  "Islamabad",  1215);
    AddFlight(602, "Karachi",    600,  "Lahore",      745);
    AddFlight(603, "Karachi",   1900,  "Quetta",     2015);
    AddFlight(604, "Karachi",   1430,  "Peshawar",   1630);

    AddFlight(701, "Islamabad",  930,  "Skardu",     1030);
    AddFlight(702, "Islamabad",  645,  "Gilgit",      745);
    AddFlight(703, "Islamabad", 2100,  "Karachi",    2300);
    AddFlight(704, "Islamabad", 1500,  "Lahore",     1550);

    AddFlight(801, "Peshawar",  1100,  "Karachi",    1310);
    AddFlight(802, "Peshawar",  1800,  "Islamabad",  1835);

    AddFlight(901, "Quetta",    1200,  "Karachi",    1315);
    AddFlight(902, "Multan",    1530,  "Karachi",    1700);
    AddFlight(903, "Gilgit",     900,  "Islamabad",  1000);
    AddFlight(904, "Skardu",    1200,  "Islamabad",  1300);
}

/* ------------------------------------------------------------------ */
/*                         DISPLAY HELPERS                            */
/* ------------------------------------------------------------------ */

/* DisplayFlightInfo -> one flight as a table row */
void DisplayFlightInfo(FlightType *flight)
{
    // setw sets column width and left aligns fields to form a readable console table.
    cout << "  " << left << setw(8)  << flight->FlightNo
         << setw(14) << flight->startCity
         << setw(9)  << FormatTime(flight->timeDepart)
         << setw(14) << flight->endCity
         << setw(9)  << FormatTime(flight->timeArrival)
         << flight->noOfPassengers << "\n";
}

void PrintFlightTableHeader()
{
    cout << "  " << left << setw(8) << "Flight"
         << setw(14) << "From" << setw(9) << "Departs"
         << setw(14) << "To"   << setw(9) << "Arrives"
         << "Passengers\n";
    cout << "  " << string(62, '-') << "\n";
}

/* Counts the nodes in a departure list / arrival list */
int CountDepartures(FlightType *p) { int n = 0; while (p) { n++; p = p->nextDeparture; } return n; }
int CountArrivals  (FlightType *p) { int n = 0; while (p) { n++; p = p->nextArrival;   } return n; }

void FreeFlightData()
{
    // Only the flight-number index is used for deletion: each flight appears there once.
    // Deleting through both linked lists would free the same node twice.
    for (int k = 0; k < flightCount; k++) {
        delete[] flightList[k].flight->startCity;
        delete[] flightList[k].flight->endCity;
        delete flightList[k].flight;
    }
    // Release city names separately, then clear pointers so no dangling list heads remain.
    for (int i = 0; i < MAXCITY; i++) {
        delete[] cityList[i].cityName;
        cityList[i] = {nullptr, nullptr, nullptr};
    }
    for (int k = 0; k < flightCount; ++k) flightList[k] = {0, nullptr};
    flightCount = 0;
}

void DisplayAllFlightsData() {
    // The numeric index already contains every flight in flight-number order.
    PrintFlightTableHeader();
    for (int i = 0; i < flightCount; ++i)
        DisplayFlightInfo(flightList[i].flight);
}
