// Console entry point: initialize the databases, then dispatch menu options 1–10.
// Each numbered operation is implemented in its matching taskXX_*.cpp file.
#include "airline_database.h"
#include "console_input.h"
#include <iostream>
using namespace std;

static void PrintMenu() {
    cout << "\n========== AEROLINE =========="
         << "\n 1. List all serviced cities"
         << "\n 2. List departures by time"
         << "\n 3. List arrivals by time"
         << "\n 4. List reachable cities"
         << "\n 5. Show shortest path (travel time)"
         << "\n 6. Find a direct/one-stop route"
         << "\n 7. Make a reservation"
         << "\n 8. Print passenger reservation schedule"
         << "\n 9. Delete passenger reservation"
         << "\n10. List passengers on a flight"
         << "\n 0. Exit\n";
}

int main() {
    // Build the shared city table and flight lists before showing any menu options.
    ReadFlightData();
    // Keep the same database between menu choices so bookings survive each operation.
    while (cin) {
        PrintMenu();
        // Read one choice at a time. Zero or the end of input closes the menu.
        int choice = AskNumber("Select option: ");
        if (!cin || choice == 0)
            break;

        // The switch connects every menu number to its corresponding project function.
        switch (choice) {
            case 1:
                DisplayAllCities();
                break;
            case 2: {
                string c = Ask("City: ");
                DisplayDepartureList(c.c_str());
                break;
            }
            case 3: {
                string c = Ask("City: ");
                DisplayArrivalList(c.c_str());
                break;
            }
            case 4: {
                string c = Ask("Starting city: ");
                DisplayCitiesFrom(c.c_str());
                break;
            }
            case 5: {
                string a = Ask("Starting city: "), b = Ask("Destination city: ");
                DisplayShortestPath(a.c_str(), b.c_str());
                break;
            }
            case 6: {
                string a = Ask("Starting city: "), b = Ask("Destination city: ");
                RouteType route = {};
                int status = FindRoute(a.c_str(), b.c_str(), route);
                printRoute(status, route);
                break;
            }
            case 7:
                MakeReservation();
                break;
            case 8:
                PrintSchedule();
                break;
            case 9:
                DeleteReserve();
                break;
            case 10:
                PrintPassengers(AskNumber("Flight number: "));
                break;
            default:
                cout << "Invalid choice. Select 0-10.\n";
        }
    }
    // Free each allocation once. Reservations first because they use flights.
    FreeReservations();
    FreeFlightData();
    cout << "Goodbye!\n";
}
