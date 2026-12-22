// Independent native tests for the 10 operations and key edge cases.
// Compile: make test-native
#include "../backend/airline_database.h"
#include <cassert>
#include <iostream>
#include <climits>
#include <cstring>
using namespace std;

// Independently enumerate time-valid paths to check Dijkstra on every pair.
// Time always increases, so the recursion cannot loop indefinitely.
static void CheckPaths(const char *city, const char *end, int firstDeparture,
                       int lastArrival, int &best) {
    if (firstDeparture >= 0 && SameCity(city, end)) {
        int elapsed = lastArrival - firstDeparture;
        if (elapsed < best) best = elapsed;
        return;
    }
    for (FlightType *p = CityDepartureList(city); p; p = p->nextDeparture) {
        int dep = ToMinutes(p->timeDepart), arr = ToMinutes(p->timeArrival);
        if (firstDeparture >= 0 && dep < lastArrival + MINLAYOVER) continue;
        int start = firstDeparture < 0 ? dep : firstDeparture;
        if (arr - start < best) CheckPaths(p->endCity, end, start, arr, best);
    }
}

int main() {
    // assert stops execution immediately if a condition is false.
    ReadFlightData();
    // 1: hash table has all 8 cities and case-insensitive lookup.
    int cityCount = 0;
    for (int i = 0; i < MAXCITY; ++i) if (cityList[i].cityName) ++cityCount;
    assert(cityCount == 8 && flightCount == 19);
    assert(FindCityIndex("lahore") == FindCityIndex("Lahore"));
    assert(FindCityIndex("Unknown") == -1);
    assert(FlightByNumber(111) && !FlightByNumber(999));
    for (int i = 1; i < flightCount; ++i)
        assert(flightList[i-1].FlightNo < flightList[i].FlightNo);

    // 2 and 3: each city's departures and arrivals are sorted.
    int depCount = 0, arrCount = 0;
    for (int i = 0; i < MAXCITY; ++i) {
        int prev = -1;
        for (FlightType *p = cityList[i].nextDeparture; p; p = p->nextDeparture) {
            assert(p->timeDepart >= prev); prev = p->timeDepart; ++depCount;
        }
        prev = -1;
        for (FlightType *p = cityList[i].nextArrival; p; p = p->nextArrival) {
            assert(p->timeArrival >= prev); prev = p->timeArrival; ++arrCount;
        }
    }
    assert(depCount == flightCount && arrCount == flightCount);

    // 4: DFS should traverse cycles safely; Lahore can reach all other cities.
    bool visited[MAXCITY] = {};
    DFS(FindCityIndex("Lahore"), visited);
    for (int i = 0; i < MAXCITY; ++i) if (cityList[i].cityName) assert(visited[i]);

    // 5: check every origin/destination against independent exhaustive search.
    int checked = 0;
    for (int a = 0; a < MAXCITY; ++a) for (int b = 0; b < MAXCITY; ++b) {
        if (a == b || !cityList[a].cityName || !cityList[b].cityName) continue;
        const char *from = cityList[a].cityName, *to = cityList[b].cityName;
        int best = INT_MAX;
        // The independent exhaustive search supplies the expected shortest cost.
        CheckPaths(from, to, -1, -1, best);
        auto path = ShortestPath(from, to);
        if (best == INT_MAX) assert(path.empty());
        else {
            assert(!path.empty());
            FlightType *first = FlightByNumber(path.front()), *last = FlightByNumber(path.back());
            assert(SameCity(first->startCity, from) && SameCity(last->endCity, to));
            assert(ToMinutes(last->timeArrival) - ToMinutes(first->timeDepart) == best);
            for (size_t k = 1; k < path.size(); ++k) {
                auto *p = FlightByNumber(path[k - 1]), *q = FlightByNumber(path[k]);
                assert(SameCity(p->endCity, q->startCity));
                assert(ToMinutes(q->timeDepart) - ToMinutes(p->timeArrival) >= 30);
            }
        }
        ++checked;
    }
    assert(checked == 56);
    assert(ShortestPath("Lahore", "Lahore").empty());

    // 6: direct flights take priority; one connection otherwise.
    RouteType route = {};
    assert(FindRoute("Lahore", "Karachi", route) == 0 && route.nHops == 1 && route.FlightNo1 == 111);
    assert(FindRoute("Lahore", "Gilgit", route) == -1);
    assert(FindRoute("Lahore", "Skardu", route) == -1);
    assert(FindRoute("Lahore", "Multan", route) == 0 && route.nHops == 1);
    assert(FindRoute("Quetta", "Peshawar", route) == 0 && route.nHops == 2);
    assert(route.FlightNo1 == 901 && route.FlightNo2 == 604);
    // Verify clock arithmetic, including exactly 30 minutes and a 29-min rejection.
    assert(ToMinutes(910) - ToMinutes(845) == 25);
    assert(AddFlight(1001, "Test A", 800, "Test B", 845));
    assert(AddFlight(1002, "Test B", 914, "Test C", 1000));
    assert(FindRoute("Test A", "Test C", route) == -1);
    assert(AddFlight(1003, "Test B", 915, "Test C", 1005));
    assert(FindRoute("Test A", "Test C", route) == 0 && route.FlightNo2 == 1003);
    assert(!AddFlight(1001, "Test A", 600, "Test C", 800)); // duplicate number
    assert(!AddFlight(1004, "Test A", 2600, "Test C", 2700)); // invalid time
    ReadFlightData();  // reset the original timetable

    // 7-10: booked flights increment counts; list is sorted by last and first.
    auto *z = CreateReservation("Zain", "Khan", ONEWAY, "Lahore", "Karachi", 1225);
    auto *a = CreateReservation("Ali", "Ahmed", ONEWAY, "Lahore", "Karachi", 1225);
    auto *b = CreateReservation("Bilal", "Ahmed", ROUNDTRIP, "Lahore", "Karachi", 1225, 1226);
    assert(z && a && b && reserveHead == a && a->nextReserve == b && reserveTail == z);
    assert(FlightByNumber(111)->noOfPassengers == 3);
    assert(FlightByNumber(602)->noOfPassengers == 1);
    assert(ReservationIncludesFlight(b, 602));
    assert(!ReservationIncludesFlight(a, 602));
    assert(!CreateReservation("A", "B", ONEWAY, "Lahore", "Karachi", 230));
    assert(!CreateReservation("A", "B", ROUNDTRIP, "Lahore", "Karachi", 1226, 1225));
    assert(!CreateReservation("A", "B", ROUNDTRIP, "Lahore", "Karachi", 1225, 1225));

    // Test removal in different list positions, not only the first booking.
    // Deleting head, tail, and remaining node must all keep list and counts correct.
    assert(DeleteReservationByName("ali", "ahmed") == 1 && reserveHead == b);
    assert(DeleteReservationById(z->id) && reserveTail == b);
    assert(DeleteReservationByName("Bilal", "Ahmed") == 1);
    assert(reserveHead == nullptr && reserveTail == nullptr);
    assert(FlightByNumber(111)->noOfPassengers == 0 && FlightByNumber(602)->noOfPassengers == 0);
    assert(DeleteReservationByName("Missing", "Person") == 0);

    // A one-stop reservation counts each leg.
    auto *connection = CreateReservation("A", "B", ONEWAY, "Quetta", "Peshawar", 1225);
    assert(connection && connection->route1.nHops == 2);
    assert(FlightByNumber(901)->noOfPassengers == 1 && FlightByNumber(604)->noOfPassengers == 1);
    FreeReservations();
    assert(FlightByNumber(901)->noOfPassengers == 0 && FlightByNumber(604)->noOfPassengers == 0);
    FreeFlightData();
    assert(flightCount == 0 && FindCityIndex("Lahore") == -1);
    cout << "All native tests passed (including 56 Dijkstra city pairs).\n";
}
