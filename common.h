// common.h - constants, input helpers and the linked Queue
#ifndef COMMON_H
#define COMMON_H

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
using namespace std;

const int MAX_LOC = 30;     // maximum locations on the map
const int MAX_INC = 500;    // maximum incidents stored
const int INF = 1000000;    // "no path"

// ---------- string helpers ----------
inline string trim(const string& s) {
    int a = 0, b = (int)s.length() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) b--;
    return s.substr(a, b - a + 1);
}

inline string toLowerText(string s) {
    for (int i = 0; i < (int)s.length(); i++)
        if (s[i] >= 'A' && s[i] <= 'Z') s[i] = s[i] - 'A' + 'a';
    return s;
}

// Converts text to a non-negative whole number. Returns false if invalid.
inline bool toInt(const string& text, int& value) {
    string s = trim(text);
    if (s.empty() || s.length() > 7) return false;
    value = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        value = value * 10 + (s[i] - '0');
    }
    return true;
}

// Splits "a|b|c" into parts[]. Returns how many parts were found.
inline int splitLine(const string& line, string parts[], int maxParts) {
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++) {
        if (line[i] == '|') {
            if (count < maxParts) parts[count++] = trim(current);
            current = "";
        } else {
            current += line[i];
        }
    }
    if (count < maxParts) parts[count++] = trim(current);
    return count;
}

// ---------- keyboard input ----------
inline string readText(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {          // input closed
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return trim(line);
}

inline int readInt(const string& prompt, int low, int high) {
    while (true) {
        int value;
        if (toInt(readText(prompt), value) && value >= low && value <= high)
            return value;
        cout << "  Enter a number from " << low << " to " << high << ".\n";
    }
}

// ---------- Queue (linked list, first in first out) ----------
// Used for waiting incidents and for the BFS frontier.
class Queue {
    struct Node {
        int value;
        Node* next;
    };
    Node* front;
    Node* rear;
    int count;
    Queue(const Queue&);                 // copying not allowed
    Queue& operator=(const Queue&);
public:
    Queue() : front(NULL), rear(NULL), count(0) {}
    ~Queue() { while (!isEmpty()) dequeue(); }

    bool isEmpty() const { return front == NULL; }
    int size() const { return count; }

    void enqueue(int v) {
        Node* n = new Node;
        n->value = v;
        n->next = NULL;
        if (rear == NULL) front = rear = n;
        else { rear->next = n; rear = n; }
        count++;
    }

    int dequeue() {                      // call only if not empty
        Node* n = front;
        int v = n->value;
        front = front->next;
        if (front == NULL) rear = NULL;
        delete n;
        count--;
        return v;
    }

    // Removes one value from anywhere (needed when a report is undone).
    void remove(int v) {
        int total = count;
        for (int i = 0; i < total; i++) {
            int x = dequeue();
            if (x != v) enqueue(x);
        }
    }
};

#endif
