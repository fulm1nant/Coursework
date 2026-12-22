#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <string>
using namespace std;

// Compare one expected CSV row; accept both LF and CRLF.
bool match(ifstream& file, const string& expected) {
    string actual;
    if (!getline(file, actual)) return false;
    if (!actual.empty() && actual.back() == '\r') actual.pop_back();
    return actual == expected;
}

int main() {
    ifstream summary("results/summary.csv"), hourly("results/hourly.csv");
    if (!match(summary, "threshold,people,over1000,max_co2,on_hours,energy_kwh")
        || !match(hourly, "threshold,people,time,co2")) {
        cerr << "FAIL: cannot read CSV headers. Run from project root.\n";
        return 1;
    }
    int limits[] = {800, 1000, 1200}, people[] = {1, 3, 5};
    int manual[] = {450, 725, 1000, 900, 1175};
    for (int p : limits) {
        for (int n : people) {
            int c = 500, peak = 500, over = 0, onHours = 0;
            for (int t = 0; t <= 168; ++t) {
                if (t > 0) {
                    int hour = (t - 1) % 24;
                    int active = (c >= p);
                    int present = (hour >= 8 && hour < 20) ? n : 0;
                    c = max(450, c + 60 * present - 25 - 375 * active);
                    onHours += active;
                    peak = max(peak, c);
                    over += (c > 1000);
                }
                if (p == 1000 && n == 5 && t >= 8 && t <= 12) {
                    if (c != manual[t - 8]) {
                        cerr << "FAIL: manual example at hour " << t << '\n';
                        return 1;
                    }
                }
                ostringstream expected;
                expected << p << ',' << n << ',' << t << ',' << c;
                if (!match(hourly, expected.str())) {
                    cerr << "FAIL: hourly row " << expected.str() << '\n';
                    return 1;
                }
            }
            ostringstream expected;
            expected << p << ',' << n << ',' << over << ',' << peak << ','
                     << onHours << ',' << fixed << setprecision(2) << onHours * 0.25;
            if (!match(summary, expected.str())) {
                cerr << "FAIL: summary row " << expected.str() << '\n';
                return 1;
            }
        }
    }
    string extra;
    if (getline(summary, extra) || getline(hourly, extra)) {
        cerr << "FAIL: unexpected extra CSV rows.\n";
        return 1;
    }
    cout << "PASS: 9 summary rows, 1521 CO2 values, "
            "manual example and all indicators.\n";
    return 0;
}
