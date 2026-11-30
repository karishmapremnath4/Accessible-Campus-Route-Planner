#include "graph.h"
#include "route.h"
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>

static const int REPEATS = 100;
static double sink = 0.0;

struct Dataset {
    const char* label;
    const char* buildings;
    const char* pathways;
};

static const char* prefName(Preference p) {
    if (p == STANDARD) return "STANDARD";
    if (p == NO_STAIRS) return "NO_STAIRS";
    return "INDOOR_PREFERRED";
}

static bool sameAnswer(const RouteResult& d, const RouteResult& a) {
    if (d.found != a.found) return false;
    return !d.found || std::fabs(d.distance - a.distance) < 1e-6;
}

static double timeSweeps(const Graph& g, Preference pref, bool useAStar, long long& explored) {
    int n = g.buildings.size;
    long long totalExplored = 0;
    auto start = std::chrono::steady_clock::now();
    for (int rep = 0; rep < REPEATS; rep++) {
        for (int s = 0; s < n; s++) {
            for (int t = s + 1; t < n; t++) {
                RouteResult r = useAStar ? aStar(g, s, t, pref) : dijkstra(g, s, t, pref);
                totalExplored += r.buildingsExplored;
                if (r.found) sink += r.distance;
            }
        }
    }
    auto stop = std::chrono::steady_clock::now();
    double total = std::chrono::duration<double>(stop - start).count();
    explored = totalExplored / REPEATS;
    return total / REPEATS;
}

static int countMismatches(const Graph& g, Preference pref) {
    int n = g.buildings.size;
    int bad = 0;
    for (int s = 0; s < n; s++) {
        for (int t = s + 1; t < n; t++) {
            if (!sameAnswer(dijkstra(g, s, t, pref), aStar(g, s, t, pref))) {
                bad++;
            }
        }
    }
    return bad;
}

int main() {
    const Dataset sets[] = {
        {"15 buildings", "data/campus_15_buildings.csv", "data/campus_15_pathways.csv"},
        {"25 buildings", "data/campus_25_buildings.csv", "data/campus_25_pathways.csv"},
        {"39 buildings", "data/buildings.csv", "data/pathways.csv"},
    };
    const Preference prefs[] = {STANDARD, NO_STAIRS, INDOOR_PREFERRED};

    std::cout << "Repeats per measurement: " << REPEATS << "\n";
    for (const Dataset& ds : sets) {
        Graph g;
        if (!loadCampusData(ds.buildings, ds.pathways, g)) {
            std::cout << "Could not load " << ds.label << "\n";
            return 1;
        }
        int n = g.buildings.size;
        std::cout << "\n" << ds.label << ", " << n * (n - 1) / 2 << " pairs\n";
        std::cout << "preference           dijkstra ms  explored     A* ms  explored  mismatches\n";
        for (Preference pref : prefs) {
            long long dExplored = 0;
            long long aExplored = 0;
            double dSec = timeSweeps(g, pref, false, dExplored);
            double aSec = timeSweeps(g, pref, true, aExplored);
            int bad = countMismatches(g, pref);
            std::cout << std::left << std::setw(21) << prefName(pref) << std::right
                      << std::fixed << std::setprecision(3)
                      << std::setw(11) << dSec * 1000.0
                      << std::setw(10) << dExplored
                      << std::setw(11) << aSec * 1000.0
                      << std::setw(10) << aExplored
                      << std::setw(12) << bad << "\n";
        }
    }
    std::cout << "\nchecksum " << sink << "\n";
    return 0;
}