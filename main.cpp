// ResQNet - Campus Emergency Dispatch and Routing System
// Dev-C++: open this file and press F11. Keep all .h and .txt files in the same folder.

#include "files.h"
#include "report.h"

int askLocation(System& sys, const string& prompt) {
    return readInt(prompt, 0, sys.map.n - 1);
}

void mapMenu(System& sys) {
    cout << "\n 1. View map   2. Add location   3. Rename location   4. Add/edit road   0. Back\n";
    int c = readInt("  Choice: ", 0, 4);
    if (c == 1) {
        sys.map.showLocations();
        cout << endl;
        sys.map.showRoads();
    } else if (c == 2 || c == 3) {
        int id = -1;
        if (c == 3) {
            sys.map.showLocations();
            id = askLocation(sys, "  Location ID: ");
        }
        string name = readText("  Name: ");
        if (name.empty() || name.find('|') != string::npos) {
            cout << "  Invalid name.\n";
            return;
        }
        if (c == 3) sys.map.names[id] = name;
        else {
            string type = readText("  Type (block/gate/hospital/station/junction): ");
            if (type.empty() || type.find('|') != string::npos || !sys.map.addLocation(name, type)) {
                cout << "  Could not add (invalid type or map full).\n";
                return;
            }
            cout << "  Added with ID " << sys.map.n - 1 << ". Now add a road to it.\n";
        }
        saveMap(sys);
    } else if (c == 4) {
        sys.map.showLocations();
        int a = askLocation(sys, "  From ID: ");
        int b = askLocation(sys, "  To ID: ");
        if (a == b) { cout << "  Choose two different locations.\n"; return; }
        sys.map.setRoad(a, b, readInt("  Travel time in minutes: ", 1, 600));
        sys.requeueWaiting();
        saveMap(sys);
        cout << "  Road saved.\n";
    }
}

void unitMenu(System& sys) {
    cout << "\n 1. List units   2. Add unit   3. Remove unit   0. Back\n";
    int c = readInt("  Choice: ", 0, 3);
    if (c == 1) {
        for (int s = 0; s < sys.map.n; s++) {
            if (sys.units.members[s].head == NULL) continue;
            cout << "  " << sys.map.names[s] << ":\n";
            for (StationList::Node* n = sys.units.members[s].head; n; n = n->next) {
                Unit* u = sys.units.table.find(n->id);
                cout << "    " << u->id << " | " << unitTypeName(u->type) << " | ";
                if (u->available) cout << "available\n";
                else cout << "busy at " << sys.map.names[u->location]
                          << " (incident #" << u->incidentId << ")\n";
            }
        }
    } else if (c == 2) {
        string id = readText("  New unit ID: ");
        if (id.empty() || id == "-" || id.find('|') != string::npos || id[0] == '#') {
            cout << "  Invalid ID.\n";
            return;
        }
        int type = readInt("  Type (0 Ambulance, 1 Fire truck, 2 Police): ", 0, 2);
        sys.map.showLocations();
        if (!sys.units.add(id, type, askLocation(sys, "  Station location ID: "))) {
            cout << "  That ID already exists.\n";
            return;
        }
        sys.undoStack.clear();
        sys.requeueWaiting();
        saveUnits(sys);
        cout << "  Unit added.\n";
    } else if (c == 3) {
        if (sys.units.remove(readText("  Unit ID: "))) {
            sys.undoStack.clear();       // old actions may mention this unit
            saveUnits(sys);
            cout << "  Unit removed.\n";
        } else cout << "  Not found, or the unit is busy.\n";
    }
}

void reportIncident(System& sys) {
    int type = readInt("  Type (0 Fire, 1 Medical, 2 Road accident, 3 Security): ", 0, 3);
    sys.map.showLocations();
    int loc = askLocation(sys, "  Location ID: ");
    int sev = readInt("  Severity (1 minor - 5 critical): ", 1, 5);
    sys.report(type, loc, sev);
}

void searchMenu(System& sys) {
    cout << "\n 1. Incident by ID   2. Unit by ID   3. Location by name\n";
    cout << " 4. All incidents sorted by ID   0. Back\n";
    int c = readInt("  Choice: ", 0, 4);
    if (c == 1) {
        Incident* i = sys.records.find(readInt("  Incident ID: ", 1, 1000000));
        if (i) sys.printIncident(*i);
        else cout << "  Not found.\n";
    } else if (c == 2) {
        Unit* u = sys.units.table.find(readText("  Unit ID (e.g. AMB1): "));
        if (u) cout << "  " << u->id << " | " << unitTypeName(u->type) << " | station "
                    << sys.map.names[u->station] << " | now at " << sys.map.names[u->location]
                    << " | " << (u->available ? "available" : "busy") << endl;
        else cout << "  Not found.\n";
    } else if (c == 3) {
        sys.map.searchByName(readText("  Name or part of it: "));
    } else if (c == 4) {
        Incident* all[MAX_INC];
        int n = sys.records.toArray(all);
        if (n == 0) cout << "  No incidents.\n";
        for (int k = 0; k < n; k++) sys.printIncident(*all[k]);
    }
}

void browseHistory(System& sys) {
    HistoryList::Node* cur = sys.history.tail;     // start at the newest
    if (cur == NULL) { cout << "  History is empty.\n"; return; }
    while (true) {
        sys.printIncident(*sys.records.find(cur->incidentId));
        string c = toLowerText(readText("  [p] older  [n] newer  [q] quit: "));
        if (c == "q") return;
        if (c == "p") {
            if (cur->prev) cur = cur->prev;
            else cout << "  This is the oldest.\n";
        } else if (c == "n") {
            if (cur->next) cur = cur->next;
            else cout << "  This is the newest.\n";
        }
    }
}

void closureMenu(System& sys) {
    cout << "\n 1. Close a road   2. Close a gate/location   3. Reopen all\n";
    cout << " 4. Connectivity check   0. Back\n";
    int c = readInt("  Choice: ", 0, 4);
    if (c == 0) return;
    if (c == 3) {
        sys.map.openAll();
        int moved = sys.requeueWaiting();
        cout << "  All roads open. " << moved << " waiting incident(s) back in the priority queue.\n";
        return;
    }
    sys.map.showLocations();
    if (c == 1) {
        sys.map.showRoads();
        int a = askLocation(sys, "  From ID: ");
        int b = askLocation(sys, "  To ID: ");
        if (sys.map.setClosed(a, b, true)) cout << "  Road closed.\n";
        else cout << "  There is no road between them.\n";
    } else if (c == 2) {
        sys.map.setLocationClosed(askLocation(sys, "  Location ID to close: "), true);
        cout << "  All its roads are closed.\n";
    }
    cout << "  Connectivity (DFS):\n";
    sys.map.checkConnectivity(askLocation(sys, "  Check from location ID: "));
}

int main() {
    System sys;
    if (!loadMap(sys) || sys.map.n == 0) {
        cout << "Put locations.txt, roads.txt and units.txt next to the program.\n";
        readText("Press Enter to exit.");
        return 1;
    }
    loadIncidents(sys);

    while (true) {
        cout << "\n========== ResQNet | time t=" << sys.clock
             << " | pending " << sys.pending.size()
             << " | waiting " << sys.waiting.size() << " ==========\n"
             << "  1. Map management         7. Search\n"
             << "  2. Rescue units           8. Browse history\n"
             << "  3. Report incident        9. Road closure / connectivity\n"
             << "  4. Dispatch most urgent  10. Station coverage (BFS)\n"
             << "  5. Release a unit        11. Network plan (Prim MST)\n"
             << "  6. Undo                  12. Reports\n"
             << " 13. Advance time           0. Exit\n";
        int c = readInt("  Choice: ", 0, 13);

        if (c == 0) break;
        else if (c == 1) mapMenu(sys);
        else if (c == 2) unitMenu(sys);
        else if (c == 3) reportIncident(sys);
        else if (c == 4) sys.dispatchNext();
        else if (c == 5) sys.release(readText("  Unit ID to release: "));
        else if (c == 6) sys.undo();
        else if (c == 7) searchMenu(sys);
        else if (c == 8) browseHistory(sys);
        else if (c == 9) closureMenu(sys);
        else if (c == 10) {
            sys.map.showLocations();
            int s = askLocation(sys, "  Station ID: ");
            sys.map.bfs(s, readInt("  Maximum road-steps: ", 0, MAX_LOC));
        }
        else if (c == 11) sys.map.prim();
        else if (c == 12) showReports(sys);
        else if (c == 13) sys.clock += readInt("  Minutes to advance: ", 1, 1000);

        saveIncidents(sys);      // save after every action
    }
    saveIncidents(sys);
    cout << "Goodbye.\n";
    return 0;
}
