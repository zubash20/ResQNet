// dispatch.h - connects the modules: report, dispatch, release, undo
#ifndef DISPATCH_H
#define DISPATCH_H

#include "graph.h"
#include "incident.h"
#include "unit.h"
#include "history.h"

// Fire -> fire truck, Medical and Road accident -> ambulance, Security -> police
inline int unitTypeFor(int incidentType) {
    if (incidentType == 0) return FIRE_TRUCK;
    if (incidentType == 3) return POLICE;
    return AMBULANCE;
}

class System {
public:
    Graph map;
    UnitManager units;
    AVLTree records;
    MaxHeap pending;
    Queue waiting;
    HistoryList history;
    UndoStack undoStack;
    int clock;     // simulation time in minutes
    int nextId;

    System() : clock(0), nextId(1) {}

    void printIncident(const Incident& i) {
        cout << "  #" << i.id << " | " << incidentTypeName(i.type)
             << " | " << map.names[i.location]
             << " | severity " << i.severity
             << " | reported t=" << i.reportTime
             << " | " << statusName(i.status);
        if (i.unitId != "-")
            cout << " | unit " << i.unitId << " | response " << i.responseTime() << " min";
        cout << endl;
    }

    void report(int type, int location, int severity) {
        if (records.size() >= MAX_INC) {
            cout << "  Incident storage is full.\n";
            return;
        }
        clock++;
        Incident inc;
        inc.id = nextId++;
        inc.type = type;
        inc.location = location;
        inc.severity = severity;
        inc.reportTime = clock;
        records.insert(inc);
        pending.push(inc);
        history.append(inc.id);

        Action a;
        a.kind = ACT_REPORT;
        a.incidentId = inc.id;
        undoStack.push(a);
        cout << "  Incident #" << inc.id << " added to the priority queue.\n";
    }

    // Takes the most urgent incident and sends the nearest free unit.
    void dispatchNext() {
        if (pending.isEmpty()) {
            cout << "  No pending incidents.\n";
            return;
        }
        Incident* inc = records.find(pending.pop());
        int need = unitTypeFor(inc->type);

        int dist[MAX_LOC], parent[MAX_LOC];
        map.dijkstra(inc->location, dist, parent);   // one run covers all stations

        Unit* best = NULL;
        for (int s = 0; s < map.n; s++) {
            if (dist[s] >= INF) continue;
            Unit* u = units.pick(s, need);
            if (u && (best == NULL || dist[s] < dist[best->station])) best = u;
        }

        cout << "\n  Most urgent: ";
        printIncident(*inc);

        if (best == NULL) {
            inc->status = WAITING;
            waiting.enqueue(inc->id);
            cout << "  No reachable " << unitTypeName(need) << " is free. Incident #"
                 << inc->id << " moved to the waiting queue.\n";
            return;
        }

        Action a;
        a.kind = ACT_DISPATCH;
        a.incidentId = inc->id;
        a.unitId = best->id;
        a.previousTurn = units.rota[best->station].current();
        undoStack.push(a);

        inc->status = DISPATCHED;
        inc->unitId = best->id;
        inc->station = best->station;
        inc->dispatchTime = clock;
        inc->travel = dist[best->station];

        best->available = false;
        best->incidentId = inc->id;
        best->location = inc->location;
        units.rota[best->station].advancePast(best->id);

        cout << "  DISPATCHED " << best->id << " (" << unitTypeName(best->type)
             << ") from " << map.names[best->station] << "\n  Route: ";
        map.printRoute(best->station, parent);
        cout << "  Estimated arrival: " << inc->travel << " min\n";
    }

    // Waiting incidents go back into the heap, which orders them by priority.
    int requeueWaiting() {
        int moved = 0;
        while (!waiting.isEmpty()) {
            Incident* inc = records.find(waiting.dequeue());
            inc->status = PENDING;
            pending.push(*inc);
            moved++;
        }
        return moved;
    }

    void release(const string& unitId) {
        Unit* u = units.table.find(unitId);
        if (u == NULL) { cout << "  No such unit.\n"; return; }
        if (u->available) { cout << "  That unit is already free.\n"; return; }

        Incident* inc = records.find(u->incidentId);
        if (inc) inc->status = RESOLVED;

        Action a;
        a.kind = ACT_RELEASE;
        a.incidentId = u->incidentId;
        a.unitId = u->id;
        undoStack.push(a);

        u->available = true;
        u->incidentId = 0;
        u->location = u->station;
        cout << "  " << u->id << " is free and back at " << map.names[u->station] << ".\n";

        if (requeueWaiting() > 0) {
            cout << "  Serving waiting incidents by priority...\n";
            int total = pending.size();
            for (int i = 0; i < total; i++) dispatchNext();
        }
    }

    void undo() {
        if (undoStack.isEmpty()) { cout << "  Nothing to undo.\n"; return; }
        Action a = undoStack.pop();
        Incident* inc = records.find(a.incidentId);
        if (inc == NULL) return;

        if (a.kind == ACT_REPORT) {
            pending.remove(a.incidentId);
            waiting.remove(a.incidentId);
            history.remove(a.incidentId);
            records.remove(a.incidentId);      // 'inc' is invalid after this
            cout << "  Undone: report of incident #" << a.incidentId << ".\n";
            return;
        }

        Unit* u = units.table.find(a.unitId);
        if (u == NULL) return;

        if (a.kind == ACT_DISPATCH) {
            u->available = true;
            u->incidentId = 0;
            u->location = u->station;
            units.rota[u->station].setTurn(a.previousTurn);
            inc->status = PENDING;
            inc->unitId = "-";
            inc->station = -1;
            inc->dispatchTime = inc->travel = 0;
            pending.push(*inc);
            cout << "  Undone: dispatch of " << u->id << " to incident #" << inc->id << ".\n";
        } else {                               // ACT_RELEASE
            u->available = false;
            u->incidentId = inc->id;
            u->location = inc->location;
            inc->status = DISPATCHED;
            cout << "  Undone: release of " << u->id << ". It is busy again.\n";
        }
    }
};

#endif
