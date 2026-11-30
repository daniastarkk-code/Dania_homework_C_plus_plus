#include <iostream>
#include <vector>
#include <string>
#include <fstream>

using namespace std;

struct Time {
    short h, m, s;

    bool operator<(const Time& other) const {
        if (h != other.h) return h < other.h;
        if (m != other.m) return m < other.m;
        return s < other.s;
    }
};

class Train {
private:
    int number;
    Time departureTime;
    string destination;

public:
    Train() : number(0), departureTime({ 0, 0, 0 }), destination("") {}
    Train(int num, Time t, string dest) : number(num), departureTime(t), destination(dest) {}

    int getNumber() const { return number; }
    string getDestination() const { return destination; }
    Time getDepartureTime() const { return departureTime; }
    void setDepartureTime(Time t) { departureTime = t; }

    bool operator<(const Train& other) const {
        return departureTime < other.departureTime;
    }

    friend ostream& operator<<(ostream& os, const Train& t) {
        os << t.number << " "
            << t.departureTime.h << " "
            << t.departureTime.m << " "
            << t.departureTime.s << " "
            << t.destination;
        return os;
    }

    friend istream& operator>>(istream& is, Train& t) {
        is >> t.number >> t.departureTime.h >> t.departureTime.m >> t.departureTime.s;
        getline(is >> ws, t.destination);
        return is;
    }

    void printPretty() const {
        cout << "Train #" << number << "\t| Time: ";

        if (departureTime.h < 10) cout << "0";
        cout << departureTime.h << ":";

        if (departureTime.m < 10) cout << "0";
        cout << departureTime.m << ":";

        if (departureTime.s < 10) cout << "0";
        cout << departureTime.s;

        cout << " | Destination: " << destination << endl;
    }
};

class Railway {
private:
    vector<Train> trains;

public:
    void addTrain(const Train& t) {
        trains.push_back(t);
        cout << "Train successfully added!" << endl;
    }

    void showAllTrains() const {
        if (trains.empty()) {
            cout << "The train list is empty." << endl;
            return;
        }
        for (size_t i = 0; i < trains.size(); ++i) {
            trains[i].printPretty();
        }
    }

    void showTrainByNumber(int number) const {
        bool found = false;
        for (size_t i = 0; i < trains.size(); ++i) {
            if (trains[i].getNumber() == number) {
                trains[i].printPretty();
                found = true;
                break;
            }
        }
        if (!found) {
            cout << "Train with number " << number << " not found." << endl;
        }
    }

    void editTrainTime(int number, Time newTime) {
        for (size_t i = 0; i < trains.size(); ++i) {
            if (trains[i].getNumber() == number) {
                trains[i].setDepartureTime(newTime);
                cout << "Departure time updated!" << endl;
                return;
            }
        }
        cout << "Train with number " << number << " not found." << endl;
    }

    void sortByDepartureTime() {
        int n = trains.size();
        if (n <= 1) return;

        for (int i = 0; i < n - 1; i++) {
            for (int j = 0; j < n - i - 1; j++) {
                if (trains[j + 1] < trains[j]) {
                    Train temp = trains[j];
                    trains[j] = trains[j + 1];
                    trains[j + 1] = temp;
                }
            }
        }
        cout << "List sorted by departure time." << endl;
    }

    void showTrainsByDestination(const string& dest) const {
        bool found = false;
        for (size_t i = 0; i < trains.size(); ++i) {
            if (trains[i].getDestination() == dest) {
                trains[i].printPretty();
                found = true;
            }
        }
        if (!found) {
            cout << "Trains to destination " << dest << " not found." << endl;
        }
    }

    void saveToFile(const string& filename) const {
        ofstream outFile(filename);
        if (!outFile) {
            cout << "Error opening file for writing!" << endl;
            return;
        }
        for (size_t i = 0; i < trains.size(); ++i) {
            outFile << trains[i] << endl;
        }
        outFile.close();
        cout << "Data successfully saved to " << filename << endl;
    }

    void loadFromFile(const string& filename) {
        ifstream inFile(filename);
        if (!inFile) {
            cout << "Error opening file for reading!" << endl;
            return;
        }

        trains.clear();
        Train t;
        while (inFile >> t) {
            trains.push_back(t);
        }
        inFile.close();
        cout << "Data successfully loaded from " << filename << endl;
    }
};

int main() {
    Railway rw;
    int choice;
    string filename = "trains.txt";

    do {
        cout << "\n--- RAILWAY STATION MENU ---\n";
        cout << "1. Add train\n";
        cout << "2. Show all trains\n";
        cout << "3. Find train by number\n";
        cout << "4. Edit departure time\n";
        cout << "5. Sort by time\n";
        cout << "6. Find trains by destination\n";
        cout << "7. Save to file\n";
        cout << "8. Load from file\n";
        cout << "0. Exit\n";
        cout << "Your choice: ";
        cin >> choice;

        if (choice == 1) {
            int num; Time t; string dest;
            cout << "Enter train number: "; cin >> num;
            cout << "Enter time (hours minutes seconds separated by space): "; cin >> t.h >> t.m >> t.s;
            cout << "Enter destination: ";
            getline(cin >> ws, dest);
            rw.addTrain(Train(num, t, dest));
        }
        else if (choice == 2) {
            rw.showAllTrains();
        }
        else if (choice == 3) {
            int num;
            cout << "Enter train number: "; cin >> num;
            rw.showTrainByNumber(num);
        }
        else if (choice == 4) {
            int num; Time t;
            cout << "Enter train number: "; cin >> num;
            cout << "Enter new time (hours minutes seconds): "; cin >> t.h >> t.m >> t.s;
            rw.editTrainTime(num, t);
        }
        else if (choice == 5) {
            rw.sortByDepartureTime();
        }
        else if (choice == 6) {
            string dest;
            cout << "Enter destination: ";
            getline(cin >> ws, dest);
            rw.showTrainsByDestination(dest);
        }
        else if (choice == 7) {
            rw.saveToFile(filename);
        }
        else if (choice == 8) {
            rw.loadFromFile(filename);
        }
    } while (choice != 0);

    return 0;
}