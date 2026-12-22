#ifndef AIRLINE_DATABASE_H
#define AIRLINE_DATABASE_H

// Header files describe the shared interface; implementations are in the .cpp files.
// Include guards above stop these definitions being read twice.
#include <string>
#include <vector>

// Limits and structures required by the EE222 project statement.
// Fixed array capacities from the assignment. MINLAYOVER is in minutes.
#define MAXCITY 30
#define MAXFLIGHT 200
#define MINLAYOVER 30
#define ROUNDTRIP 0
#define ONEWAY 1

// The same flight node belongs to two different linked lists.
// The flight-number array also points to this node; it does not copy it.
// One dynamically allocated flight record. The two next pointers are independent:
// nextDeparture links flights leaving the same city; nextArrival links arrivals.
struct FlightType {
    int FlightNo;
    char *startCity;
    int timeDepart;              // HHMM, for example 830 = 08:30
    char *endCity;
    int timeArrival;
    int noOfPassengers;
    FlightType *nextDeparture;
    FlightType *nextArrival;
};

struct CityListType {
    char *cityName;               // nullptr means an unused hash-table slot
    FlightType *nextDeparture;    // head of sorted departure list
    FlightType *nextArrival;      // head of sorted arrival list
};

// Index entry for binary search: number + address of the original flight node.
struct FlightNumberListType {
    int FlightNo;
    FlightType *flight;
};

// The reservation database supports at most two flights per direction.
struct RouteType {
    int Day;                      // MMDD
    int nHops;                    // 1 or 2
    int FlightNo1;
    int FlightNo2;
};

// Each passenger booking is a single node in a singly linked list.
// route1 is outbound; route2 is empty for one-way trips.
struct ReservationType {
    char *firstName;
    char *lastName;
    int tripType;
    RouteType route1;
    RouteType route2;
    ReservationType *nextReserve;
    // These fields preserve the existing GUI's booking reference and full dates.
    // The required RouteType and linked-list fields above remain unchanged.
    int id;
    int outboundYear;
    int returnYear;
};

// One shared database, defined in flight_database.cpp.
// extern declares variables without allocating another copy. Their definitions
// live in the implementation files, shared by console and web builds.
extern CityListType cityList[MAXCITY];
extern FlightNumberListType flightList[MAXFLIGHT];
extern int flightCount;
extern ReservationType *reserveHead, *reserveTail;

// Shared flight database functions; tasks 1–3 use these helpers.
// These declarations tell the compiler argument and return types.
// A pointer result of nullptr normally means the requested record was not found.
bool SameCity(const char *a, const char *b);
std::string FormatTime(int hhmm);
int ToMinutes(int hhmm);
int Hash(const char *cityName);
int FindCityIndex(const char *cityName);
int GetOrAddCity(const char *cityName);
void InitCityList();
FlightType *MakeFlightNode(int flightNo, const char *startCity, int timeDepart,
                           const char *endCity, int timeArrival);
void InsertDeparture(int cityIndex, FlightType *flight);
void InsertArrival(int cityIndex, FlightType *flight);
bool InsertFlightNumber(FlightType *flight);
FlightType *AddFlight(int flightNo, const char *startCity, int timeDepart,
                      const char *endCity, int timeArrival);
void ReadFlightData();
void FreeFlightData();
FlightType *FlightByNumber(int flightNo);     // binary search
FlightType *CityDepartureList(const char *cityName);
FlightType *CityArrivalList(const char *cityName);
void DisplayFlightInfo(FlightType *flight);
void PrintFlightTableHeader();
void DisplayAllFlightsData();
int CountDepartures(FlightType *head);
int CountArrivals(FlightType *head);
void DisplayAllCities();                     // operation 1
void DisplayDepartureList(const char *cityName); // operation 2
void DisplayArrivalList(const char *cityName);   // operation 3

// Tasks 4–6: graph functions (one implementation file per task).
// visited[] is indexed by city hash-table slot, not by flight number.
void DFS(int cityIndex, bool visited[]);
void DisplayCitiesFrom(const char *startCity); // operation 4
// Returns a sequence of flight numbers; no two-hop limit for shortest path.
std::vector<int> ShortestPath(const char *startCity, const char *endCity);
void DisplayShortestPath(const char *startCity, const char *endCity); // operation 5
// All valid direct routes, or one-stop routes only if no direct flight exists.
std::vector<RouteType> FindRoutes(const char *startCity, const char *endCity);
// The reference parameter (&route) lets the caller receive the chosen route.
// Return 0 for success or -1 for no valid route.
int FindRoute(const char *startCity, const char *endCity, RouteType &route); // operation 6
int findRoute(const char *startCity, const char *endCity, RouteType &route);
void printRoute(int ifExists, RouteType route);

// Shared passenger database helpers, implemented in reservation_database.cpp.
// Tasks 7 and 9 use these to keep all linked-list changes in one place.
int CompareNames(const char *a, const char *b);
void InsertReservation(ReservationType *reservation);
void ChangeRouteCounts(const RouteType &route, int change);
void RestoreReservationId(ReservationType *reservation, int restoredId);
void RemoveReservation(ReservationType **link);

// Task 7: validate dates, construct a node using the shared database and book it.
// A default argument allows console calls to omit the calendar year.
bool ValidDate(int day, int year = 0);
ReservationType *MakeReserveNode(const char *firstName, const char *lastName,
                                int tripType, RouteType route1, RouteType route2);
ReservationType *CreateReservation(const char *firstName, const char *lastName,
                                   int tripType, const char *from, const char *to,
                                   int departDate, int returnDate = 0);
// The GUI supplies selected flight numbers. This checks the same FindRoutes rules.
// Dates use YYYYMMDD in the GUI or MMDD in the console.
ReservationType *CreateSelectedReservation(const char *firstName, const char *lastName,
    int tripType, int departDate, int returnDate, int flight1, int flight2,
    int return1, int return2, int restoredId = 0);

void MakeReservation();                       // operation 7 (console prompt)
// Task 8: print reservation schedules.
void PrintReservation(ReservationType *reservation);
void PrintAllReservations();
void PrintSchedule();                         // operation 8 (console prompt)
// Task 9: remove bookings.
int DeleteReservationByName(const char *firstName, const char *lastName);
bool DeleteReservationById(int id);
void DeleteReserve();                        // operation 9 (console prompt)
// Task 10: check and list passengers by flight number.
bool ReservationIncludesFlight(const ReservationType *reservation, int flightNo);
void PrintPassengers(int flightNo);           // operation 10
void FreeReservations();

#endif
