// history.h - doubly linked history log and undo stack
#ifndef HISTORY_H
#define HISTORY_H

#include "common.h"

// ---------- Doubly linked list of incident IDs ----------
class HistoryList {
public:
    struct Node {
        int incidentId;
        Node* prev;
        Node* next;
    };
    Node* head;
    Node* tail;

    HistoryList() : head(NULL), tail(NULL) {}
    ~HistoryList() { while (head) remove(head->incidentId); }

    void append(int id) {
        Node* n = new Node;
        n->incidentId = id;
        n->prev = tail;
        n->next = NULL;
        if (tail) tail->next = n;
        else head = n;
        tail = n;
    }

    void remove(int id) {
        for (Node* n = head; n; n = n->next)
            if (n->incidentId == id) {
                if (n->prev) n->prev->next = n->next;
                else head = n->next;
                if (n->next) n->next->prev = n->prev;
                else tail = n->prev;
                delete n;
                return;
            }
    }
private:
    HistoryList(const HistoryList&);
    HistoryList& operator=(const HistoryList&);
};

// ---------- Stack of actions that can be undone ----------
const int ACT_REPORT = 0, ACT_DISPATCH = 1, ACT_RELEASE = 2;

struct Action {
    int kind;
    int incidentId;
    string unitId;
    string previousTurn;   // restores the station rotation
    Action() : kind(ACT_REPORT), incidentId(0) {}
};

class UndoStack {
    struct Node { Action data; Node* next; };
    Node* top;
    UndoStack(const UndoStack&);
    UndoStack& operator=(const UndoStack&);
public:
    UndoStack() : top(NULL) {}
    ~UndoStack() { clear(); }

    bool isEmpty() const { return top == NULL; }

    void push(const Action& a) {
        Node* n = new Node;
        n->data = a;
        n->next = top;
        top = n;
    }

    Action pop() {               // call only if not empty
        Node* n = top;
        Action a = n->data;
        top = n->next;
        delete n;
        return a;
    }

    void clear() { while (top) pop(); }
};

#endif
