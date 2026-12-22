// files.h - loading and saving plain text files ( fields separated by | )
#ifndef FILES_H
#define FILES_H

#include "dispatch.h"

// Reads the next line that is not empty and not a # comment.
inline bool nextLine(ifstream& in, string& line) {
    while (getline(in, line)) {
        line = trim(line);
        if (!line.empty() && line[0] != '#') return true;
    }
    return false;
}

// Locations must be numbered 0, 1, 2, ... in order.
inline bool loadMap(System& sys) {
    ifstream loc("locations.txt");
    if (!loc) { cout << "Cannot open locations.txt\n"; return false; }
    string line, p[10];
    while (nextLine(loc, line)) {
        int id;
        if (splitLine(line, p, 10) != 3 || !toInt(p[0], id) || id != sys.map.n
            || !sys.map.addLocation(p[1], p[2])) {
            cout << "Bad line in locations.txt: " << line << endl;
            return false;
        }
    }

    ifstream roads("roads.txt");
    if (!roads) { cout << "Cannot open roads.txt\n"; return false; }
    while (nextLine(roads, line)) {
        int a, b, w;
        if (splitLine(line, p, 10) != 3 || !toInt(p[0], a) || !toInt(p[1], b) || !toInt(p[2], w)
            || !sys.map.valid(a) || !sys.map.valid(b) || a == b || w <= 0) {
            cout << "Bad line in roads.txt: " << line << endl;
            return false;
        }
        sys.map.setRoad(a, b, w);
    }

    ifstream un("units.txt");
    if (!un) { cout << "Cannot open units.txt\n"; return false; }
    while (nextLine(un, line)) {
        int type, station;
        if (splitLine(line, p, 10) != 3 || !toInt(p[1], type) || !toInt(p[2], station)
            || type > 2 || !sys.map.valid(station) || !sys.units.add(p[0], type, station)) {
            cout << "Bad line in units.txt: " << line << endl;
            return false;
        }
    }
    return true;
}

// incidents.txt is created by the program. A missing file is fine.
inline void loadIncidents(System& sys) {
    ifstream in("incidents.txt");
    if (!in) return;
    string line, p[10];
    if (!nextLine(in, line)) return;
    if (splitLine(line, p, 10) == 2) {       // first line: clock|nextId
        toInt(p[0], sys.clock);
        toInt(p[1], sys.nextId);
    }
    while (nextLine(in, line) && sys.records.size() < MAX_INC) {
        if (splitLine(line, p, 10) != 10) continue;
        Incident i;
        if (!toInt(p[0], i.id) || !toInt(p[1], i.type) || !toInt(p[2], i.location)
            || !toInt(p[3], i.severity) || !toInt(p[4], i.reportTime) || !toInt(p[5], i.status)
            || !toInt(p[6], i.dispatchTime) || !toInt(p[7], i.travel)
            || i.type > 3 || i.status > 3 || !sys.map.valid(i.location)) continue;
        if (!toInt(p[8], i.station) || !sys.map.valid(i.station)) i.station = -1;
        i.unitId = p[9];

        if (i.status == DISPATCHED) {
            Unit* u = sys.units.table.find(i.unitId);
            if (u && u->available) {
                u->available = false;
                u->incidentId = i.id;
                u->location = i.location;
            } else {                         // unit no longer exists
                i.status = PENDING;
                i.unitId = "-";
                i.station = -1;
            }
        }
        if (i.status == RESOLVED && i.station == -1) continue;

        sys.records.insert(i);
        sys.history.append(i.id);
        if (i.status == PENDING) sys.pending.push(i);
        if (i.status == WAITING) sys.waiting.enqueue(i.id);
    }
}

inline void saveIncidents(System& sys) {
    ofstream out("incidents.txt");
    out << sys.clock << "|" << sys.nextId << "\n";
    Incident* all[MAX_INC];
    int n = sys.records.toArray(all);
    for (int k = 0; k < n; k++) {
        Incident& i = *all[k];
        out << i.id << "|" << i.type << "|" << i.location << "|" << i.severity << "|"
            << i.reportTime << "|" << i.status << "|" << i.dispatchTime << "|"
            << i.travel << "|" << i.station << "|" << i.unitId << "\n";
    }
}

inline void saveMap(System& sys) {
    ofstream loc("locations.txt");
    loc << "# id|name|type\n";
    for (int i = 0; i < sys.map.n; i++)
        loc << i << "|" << sys.map.names[i] << "|" << sys.map.types[i] << "\n";

    ofstream roads("roads.txt");
    roads << "# from|to|minutes\n";
    for (int i = 0; i < sys.map.n; i++)
        for (int j = i + 1; j < sys.map.n; j++)
            if (sys.map.weight[i][j] > 0)
                roads << i << "|" << j << "|" << sys.map.weight[i][j] << "\n";
}

inline void saveUnits(System& sys) {
    ofstream out("units.txt");
    out << "# unitId|type(0=ambulance,1=fire,2=police)|stationLocationId\n";
    for (int s = 0; s < sys.map.n; s++)
        for (StationList::Node* n = sys.units.members[s].head; n; n = n->next)
            out << n->id << "|" << sys.units.table.find(n->id)->type << "|" << s << "\n";
}

#endif
