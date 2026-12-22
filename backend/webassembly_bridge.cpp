// WebAssembly bridge: converts the shared C++ database results into JSON.
// The browser passes inputs through shared memory and reads the results as JSON.
#include "airline_database.h"
#include <string>
using namespace std;

// A fixed buffer for each UTF-8 string input; JS writes into WASM memory.
// The browser checks byte length so these buffers cannot overflow.
static char input1[512], input2[512];
static string output;

// Quote JSON strings safely (names can contain quotes, slashes, or controls).
static string Quote(const char *s) {
    string result = "\"";
    const char hex[] = "0123456789abcdef";
    for (; *s; ++s) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            result += '\\';
            result += char(c);
        } else if (c < 32) {
            result += "\\u00";
            result += hex[c >> 4];
            result += hex[c & 15];
        } else
            result += char(c);
    }
    return result + "\"";
}

// Serialize a flight into a JSON object. Times are converted to minutes for the GUI.
static string FlightJson(const FlightType *f) {
    if (!f)
        return "null";
    return "{\"no\":" + to_string(f->FlightNo) + ",\"from\":" + Quote(f->startCity) +
           ",\"to\":" + Quote(f->endCity) + ",\"dep\":" + to_string(ToMinutes(f->timeDepart)) +
           ",\"arr\":" + to_string(ToMinutes(f->timeArrival)) +
           ",\"passengers\":" + to_string(f->noOfPassengers) + "}";
}

// Convert an ordered list of flight numbers into a JSON array of flight objects.
static string FlightListJson(const vector<int> &numbers) {
    string s = "[";
    for (int no : numbers) {
        if (s.size() > 1)
            s += ",";
        s += FlightJson(FlightByNumber(no));
    }
    return s + "]";
}

// A route stores one or two flight IDs; the GUI needs the complete flight records.
static string RouteJson(const RouteType &r) {
    vector<int> numbers;
    if (r.nHops >= 1)
        numbers.push_back(r.FlightNo1);
    if (r.nHops == 2)
        numbers.push_back(r.FlightNo2);
    return FlightListJson(numbers);
}

static string DateJson(int day, int year) {
    // The GUI always sends a full year. Format it as YYYY-MM-DD for date inputs.
    if (!day)
        return "null";
    string month = to_string(day / 100), date = to_string(day % 100);
    if (month.size() == 1)
        month = "0" + month;
    if (date.size() == 1)
        date = "0" + date;
    string dateText = to_string(year) + "-" + month + "-" + date;
    return Quote(dateText.c_str());
}

// Serialize one booking including its reference, dates and both directions.
static string ReservationJson(const ReservationType *r) {
    if (!r)
        return "null";
    return "{\"id\":\"AL-" + to_string(r->id) + "\",\"first\":" + Quote(r->firstName) +
           ",\"last\":" + Quote(r->lastName) + ",\"trip\":\"" +
           (r->tripType == ROUNDTRIP ? "roundtrip" : "oneway") +
           "\",\"date\":" + DateJson(r->route1.Day, r->outboundYear) +
           ",\"returnDate\":" + DateJson(r->route2.Day, r->returnYear) +
           ",\"legs\":" + RouteJson(r->route1) + ",\"returnLegs\":" + RouteJson(r->route2) + "}";
}

// The default value includes everyone. A flight number restricts the list to its passengers.
static string ReservationsJson(int flightNo = -1) {
    string s = "[";
    // The C++ linked list is already sorted by last/first name.
    for (ReservationType *r = reserveHead; r; r = r->nextReserve) {
        if (flightNo != -1 && !ReservationIncludesFlight(r, flightNo))
            continue;
        if (s.size() > 1)
            s += ",";
        s += ReservationJson(r);
    }
    return s + "]";
}

// C linkage prevents C++ name mangling, allowing JavaScript to find these exports.
extern "C" {
// JS obtains the address of one of our two string buffers.
char *web_input(int number) {
    return number == 1 ? input1 : input2;
}

// Each case exposes one backend operation. Returned pointer is valid until
// the next web_call; JS immediately copies and parses its UTF-8 JSON text.
const char *web_call(int op, int a, int b, int c, int d, int e, int f, int g, int h) {
    // op is a command ID, not the console menu number. a–h carry optional integer
    // arguments (flight IDs, date, trip type, etc.); input1/input2 carry strings.
    switch (op) {
        case 0: // Initialize flight and reservation databases.
            ReadFlightData();
            output = "true";
            break;
        case 1: // Task 1: serviced cities.
            output = "[";
            for (int i = 0; i < MAXCITY; ++i) {
                if (!cityList[i].cityName)
                    continue;
                if (output.size() > 1)
                    output += ",";
                output += Quote(cityList[i].cityName);
            }
            output += "]";
            break;
        case 2: { // All flights, already sorted by flight number.
            vector<int> numbers;
            for (int i = 0; i < flightCount; ++i)
                numbers.push_back(flightList[i].FlightNo);
            output = FlightListJson(numbers);
            break;
        }
        case 3: { // Task 6: direct/one-stop route(s).
            output = "[";
            for (const RouteType &route : FindRoutes(input1, input2)) {
                if (output.size() > 1)
                    output += ",";
                output += RouteJson(route);
            }
            output += "]";
            break;
        }
        case 4: { // Task 5: shortest valid travel time (Dijkstra).
            vector<int> path = ShortestPath(input1, input2);
            // Wrap the single path in an array so both search modes return the same shape.
            output = path.empty() ? "[]" : "[" + FlightListJson(path) + "]";
            break;
        }
        case 5: { // Tasks 2 and 3: traverse the appropriate sorted linked list.
            vector<int> numbers;
            // The schedule flag selects both the list head and the link followed at each step.
            FlightType *p = a ? CityArrivalList(input1) : CityDepartureList(input1);
            while (p) {
                numbers.push_back(p->FlightNo);
                p = a ? p->nextArrival : p->nextDeparture;
            }
            output = FlightListJson(numbers);
            break;
        }
        case 6: { // Task 4: DFS reachable cities.
            int start = FindCityIndex(input1);
            bool visited[MAXCITY] = {};
            DFS(start, visited);
            output = "[";
            for (int i = 0; i < MAXCITY; ++i) {
                if (i != start && visited[i]) {
                    if (output.size() > 1)
                        output += ",";
                    output += Quote(cityList[i].cityName);
                }
            }
            output += "]";
            break;
        }
        case 7: // Task 8: GUI displays the reservation schedule(s).
            output = ReservationsJson();
            break;
        case 8: // Task 7: validate selected route and insert reservation.
            // Buffers hold names. Integers carry trip type, dates, flight IDs and booking ID.
            output =
                ReservationJson(CreateSelectedReservation(input1, input2, a, b, c, d, e, f, g, h));
            break;
        case 9: // Task 9: remove selected booking and update passenger counts.
            output = DeleteReservationById(a) ? "true" : "false";
            break;
        case 10: // Task 10: passengers on the selected flight.
            output = ReservationsJson(a);
            break;
        default:
            output = "null";
    }
    // output is static, so its address survives the return. JS copies it immediately.
    return output.c_str();
}
}
