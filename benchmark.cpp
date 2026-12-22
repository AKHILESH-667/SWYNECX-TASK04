// Swynex C++ Internship - Task 04: Benchmark and document
// Run:  ./benchmark            (allocate the practice data)
//       ./benchmark test       (run the validation cases)
//       ./benchmark bench      (time increasing input sizes)
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

// One row of the input file.
struct Shipment {
    string id;
    string zone;
    int weight;        // practice units
    int priority;      // 3 = high, 2 = medium, 1 = low
    int capacity;      // capacity of the one vehicle this row adds to the fleet
};

// Result of one allocation run.
struct Result {
    vector<string> assigned;  // "shipment,vehicle" lines (filled only if wanted)
    vector<string> oversized; // IDs that fit in NO vehicle
    size_t placed = 0;
    size_t unplaced = 0;      // fits a vehicle, but no room is left
    size_t used = 0;          // vehicles carrying at least one shipment
    uint64_t checks = 0;      // how many times a vehicle was examined
};

const string HEADER = "shipment_id,zone,weight,priority,vehicle_capacity";

// Converts text to a positive whole number, or throws. "6kg" and "-2" are rejected.
int positiveInt(const string& text, const string& field) {
    if (text.empty() || text.size() > 9 ||
        text.find_first_not_of("0123456789") != string::npos || stoi(text) == 0)
        throw runtime_error(field + " must be a positive whole number, got '" + text + "'");
    return stoi(text);
}

// Reads CSV from any stream (a file or a test string). Missing values are never filled in.
vector<Shipment> load(istream& in) {
    string line;
    if (!getline(in, line)) throw runtime_error("input is empty");
    if (!line.empty() && line.back() == '\r') line.pop_back();   // Windows line ending
    if (line != HEADER) throw runtime_error("header must be: " + HEADER);

    vector<Shipment> items;
    set<string> seen;
    for (int row = 2; getline(in, line); ++row) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        string where = "row " + to_string(row) + ": ";

        vector<string> f;
        string cell;
        stringstream ss(line + ",");   // extra comma keeps an empty last field
        while (getline(ss, cell, ',')) f.push_back(cell);
        if (f.size() != 5) throw runtime_error(where + "expected 5 fields");
        for (const string& v : f)
            if (v.empty()) throw runtime_error(where + "missing value");

        int p = f[3] == "high" ? 3 : f[3] == "medium" ? 2 : f[3] == "low" ? 1 : 0;
        if (p == 0) throw runtime_error(where + "priority must be high, medium or low");
        if (!seen.insert(f[0]).second) throw runtime_error(where + "duplicate shipment_id " + f[0]);

        items.push_back({f[0], f[1], positiveInt(f[2], where + "weight"), p,
                         positiveInt(f[4], where + "vehicle_capacity")});
    }
    if (items.empty()) throw runtime_error("no data rows");
    return items;
}

// Priority order (high first, then ID), then FIRST FIT:
// each shipment goes into the first vehicle that still has room.
Result allocate(vector<Shipment> items, bool keepLines) {
    vector<int> room;          // free space per vehicle, in input order
    vector<string> vehicle;    // vehicle name = ID of the row that supplied it
    int largest = 0;
    for (const Shipment& s : items) {
        room.push_back(s.capacity);
        vehicle.push_back("V-" + s.id);
        largest = max(largest, s.capacity);
    }
    vector<bool> isUsed(room.size(), false);

    sort(items.begin(), items.end(), [](const Shipment& a, const Shipment& b) {
        return a.priority != b.priority ? a.priority > b.priority : a.id < b.id;
    });

    Result r;
    for (const Shipment& s : items) {
        if (s.weight > largest) { r.oversized.push_back(s.id); continue; }
        size_t i = 0;
        while (i < room.size() && room[i] < s.weight) ++i;
        r.checks += min(i + 1, room.size());
        if (i == room.size()) { ++r.unplaced; continue; }
        room[i] -= s.weight;
        ++r.placed;
        if (!isUsed[i]) { isUsed[i] = true; ++r.used; }
        if (keepLines) r.assigned.push_back(s.id + "," + vehicle[i]);
    }
    return r;
}

// Makes SYNTHETIC data. A fixed seed gives the same rows on every computer.
vector<Shipment> synthetic(int n) {
    mt19937 gen(42);
    auto pick = [&](int low, int high) { return low + static_cast<int>(gen() % (high - low + 1)); };
    vector<Shipment> items;
    for (int i = 1; i <= n; ++i) {
        stringstream id;
        id << "SYNTH-" << setw(6) << setfill('0') << i;
        string zone(1, static_cast<char>('A' + pick(0, 2)));
        int w = pick(1, 19), p = pick(1, 3), c = pick(38, 96);
        items.push_back({id.str(), zone, w, p, c});
    }
    return items;
}

int runBenchmark() {
    ofstream out("output/benchmark-results.csv");
    if (!out) { cerr << "Cannot write to output/ (run from the project folder)\n"; return 1; }
    out << "input_size,median_ms,min_ms,max_ms,vehicle_checks,placed,vehicles_used\n";
    for (int n : {24, 240, 2400, 24000, 96000}) {
        vector<Shipment> data = synthetic(n);   // made BEFORE the timer starts
        vector<double> ms;
        Result r;
        for (int run = 0; run < 5; ++run) {
            auto start = chrono::steady_clock::now();
            r = allocate(data, false);          // timed: copy + setup + sort + first fit
            auto stop = chrono::steady_clock::now();
            ms.push_back(chrono::duration<double, milli>(stop - start).count());
        }
        sort(ms.begin(), ms.end());
        out << n << ',' << fixed << setprecision(3) << ms[2] << ',' << ms[0] << ',' << ms[4]
            << ',' << r.checks << ',' << r.placed << ',' << r.used << '\n';
        cout << "n=" << n << "  median=" << ms[2] << " ms  checks=" << r.checks << '\n';
    }
    return 0;
}

// Runs one CSV text and describes what happened in a short sentence.
string observe(const string& rows) {
    try {
        istringstream in(rows);
        Result r = allocate(load(in), false);
        return "placed=" + to_string(r.placed) + " oversized=" + to_string(r.oversized.size()) +
               " unplaced=" + to_string(r.unplaced);
    } catch (const exception& e) {
        return string("error: ") + e.what();
    }
}

int runTests() {
    ifstream file("data/practice-data.csv");
    stringstream practice;
    practice << file.rdbuf();
    const string H = HEADER + "\n";

    struct Case { string id, name, input, expected; };
    vector<Case> cases = {
        {"T01", "Normal input (24 practice rows)", practice.str(), "placed=24 oversized=0 unplaced=0"},
        {"T02", "Empty input", "", "error: input is empty"},
        {"T03", "Constraint violation: negative weight", H + "X1,A,-5,low,50\n",
         "error: row 2: weight must be a positive whole number, got '-5'"},
        {"T04", "Missing value", H + "X1,A,,low,50\n", "error: row 2: missing value"},
        {"T05", "Oversized item (51 > largest capacity 50)", H + "X1,A,51,high,50\nX2,A,10,low,40\n",
         "placed=1 oversized=1 unplaced=0"},
        {"T06", "Boundary: weight equals capacity", H + "X1,A,50,high,50\n", "placed=1 oversized=0 unplaced=0"},
        {"T07", "Fits a vehicle but no room left", H + "X1,A,30,high,50\nX2,A,30,low,20\n",
         "placed=1 oversized=0 unplaced=1"},
        {"T08", "Duplicate ID", H + "X1,A,5,low,50\nX1,B,6,low,50\n", "error: row 3: duplicate shipment_id X1"},
    };

    ofstream out("output/validation-results.csv");
    if (!out) { cerr << "Cannot write to output/ (run from the project folder)\n"; return 1; }
    out << "test_id,test_case,expected,observed,pass_fail,evidence\n";
    int failed = 0;
    for (const Case& c : cases) {
        string got = observe(c.input);
        bool ok = got == c.expected;
        failed += !ok;
        out << c.id << ",\"" << c.name << "\",\"" << c.expected << "\",\"" << got << "\","
            << (ok ? "PASS" : "FAIL") << ",output/test-log.txt\n";
        cout << c.id << ' ' << (ok ? "PASS" : "FAIL") << " | " << c.name << " | " << got << '\n';
    }
    cout << cases.size() - failed << '/' << cases.size() << " passed\n";
    return failed ? 1 : 0;
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "test") return runTests();
    if (mode == "bench") return runBenchmark();

    string path = argc > 1 ? mode : "data/practice-data.csv";
    ifstream in(path);
    if (!in) { cerr << "Error: cannot open " << path << '\n'; return 1; }
    try {
        Result r = allocate(load(in), true);
        ofstream out("output/allocation.csv");
        if (!out) throw runtime_error("cannot write output/allocation.csv");
        out << "shipment_id,vehicle_id\n";
        for (const string& line : r.assigned) out << line << '\n';
        for (const string& id : r.oversized) out << id << ",OVERSIZED\n";
        cout << "placed=" << r.placed << " oversized=" << r.oversized.size()
             << " unplaced=" << r.unplaced << " vehicles_used=" << r.used << '\n';
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
