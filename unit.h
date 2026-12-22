// unit.h - hash table (chaining), station lists (singly + circular)
#ifndef UNIT_H
#define UNIT_H

#include "common.h"

// unit types
const int AMBULANCE = 0, FIRE_TRUCK = 1, POLICE = 2;

inline string unitTypeName(int t) {
    const string names[3] = { "Ambulance", "Fire truck", "Police" };
    return names[t];
}

struct Unit {
    string id;
    int type;
    int station;      // home location
    int location;     // current location
    bool available;
    int incidentId;   // 0 if free

    Unit() : type(0), station(0), location(0), available(true), incidentId(0) {}
};

// ---------- Hash table with chaining ----------
class HashTable {
    static const int SIZE = 31;
    struct Node { Unit data; Node* next; };
    Node* bucket[SIZE];

    int hash(const string& key) const {
        unsigned int h = 0;
        for (int i = 0; i < (int)key.length(); i++) h = h * 31 + (unsigned char)key[i];
        return h % SIZE;
    }
    HashTable(const HashTable&);
    HashTable& operator=(const HashTable&);
public:
    HashTable() { for (int i = 0; i < SIZE; i++) bucket[i] = NULL; }
    ~HashTable() {
        for (int i = 0; i < SIZE; i++)
            while (bucket[i]) {
                Node* n = bucket[i];
                bucket[i] = n->next;
                delete n;
            }
    }

    Unit* find(const string& id) {
        for (Node* n = bucket[hash(id)]; n; n = n->next)
            if (n->data.id == id) return &n->data;
        return NULL;
    }

    bool insert(const Unit& u) {
        if (find(u.id)) return false;
        int h = hash(u.id);
        Node* n = new Node;
        n->data = u;
        n->next = bucket[h];
        bucket[h] = n;
        return true;
    }

    void remove(const string& id) {
        Node** link = &bucket[hash(id)];
        while (*link) {
            if ((*link)->data.id == id) {
                Node* dead = *link;
                *link = dead->next;
                delete dead;
                return;
            }
            link = &(*link)->next;
        }
    }
};

// ---------- Singly linked list: units belonging to one station ----------
class StationList {
public:
    struct Node { string id; Node* next; };
    Node* head;

    StationList() : head(NULL) {}
    ~StationList() {
        while (head) {
            Node* n = head;
            head = head->next;
            delete n;
        }
    }
    void add(const string& id) {
        Node* n = new Node;
        n->id = id;
        n->next = NULL;
        Node** link = &head;
        while (*link) link = &(*link)->next;
        *link = n;
    }
    void remove(const string& id) {
        Node** link = &head;
        while (*link) {
            if ((*link)->id == id) {
                Node* dead = *link;
                *link = dead->next;
                delete dead;
                return;
            }
            link = &(*link)->next;
        }
    }
private:
    StationList(const StationList&);
    StationList& operator=(const StationList&);
};

// ---------- Circular linked list: whose turn is it at a station ----------
class CircularList {
    struct Node { string id; Node* next; };
    Node* turn;       // unit that should be tried first
    int count;
    CircularList(const CircularList&);
    CircularList& operator=(const CircularList&);
public:
    CircularList() : turn(NULL), count(0) {}
    ~CircularList() {
        while (turn) {
            string id = turn->id;    // copy, because the node gets deleted
            remove(id);
        }
    }

    int size() const { return count; }
    string current() const { return turn ? turn->id : ""; }

    // k-th unit counting from the current turn
    string at(int k) const {
        Node* n = turn;
        for (int i = 0; i < k; i++) n = n->next;
        return n->id;
    }

    // New unit joins at the end of the rotation (just before 'turn').
    void add(const string& id) {
        Node* n = new Node;
        n->id = id;
        if (turn == NULL) {
            n->next = n;
            turn = n;
        } else {
            Node* last = turn;
            while (last->next != turn) last = last->next;
            last->next = n;
            n->next = turn;
        }
        count++;
    }

    void remove(const string& id) {
        if (turn == NULL) return;
        Node* prev = turn;
        while (prev->next != turn) prev = prev->next;
        Node* n = turn;
        for (int i = 0; i < count; i++) {
            if (n->id == id) {
                if (count == 1) turn = NULL;
                else {
                    prev->next = n->next;
                    if (n == turn) turn = n->next;
                }
                delete n;
                count--;
                return;
            }
            prev = n;
            n = n->next;
        }
    }

    void setTurn(const string& id) {
        Node* n = turn;
        for (int i = 0; i < count; i++) {
            if (n->id == id) { turn = n; return; }
            n = n->next;
        }
    }

    // After 'id' is used, the unit after it gets the next turn.
    void advancePast(const string& id) {
        setTurn(id);
        if (turn && turn->id == id) turn = turn->next;
    }
};

// ---------- Unit manager ----------
class UnitManager {
public:
    HashTable table;
    StationList members[MAX_LOC];
    CircularList rota[MAX_LOC];

    bool add(const string& id, int type, int station) {
        Unit u;
        u.id = id;
        u.type = type;
        u.station = u.location = station;
        if (!table.insert(u)) return false;
        members[station].add(id);
        rota[station].add(id);
        return true;
    }

    bool remove(const string& id) {
        Unit* u = table.find(id);
        if (u == NULL || !u->available) return false;
        int station = u->station;
        members[station].remove(id);
        rota[station].remove(id);
        table.remove(id);
        return true;
    }

    // First free unit of this type, following the station's rotation.
    Unit* pick(int station, int type) {
        for (int k = 0; k < rota[station].size(); k++) {
            Unit* u = table.find(rota[station].at(k));
            if (u && u->available && u->type == type) return u;
        }
        return NULL;
    }
};

#endif
