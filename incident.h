// incident.h - Incident record, max-heap priority queue, AVL tree
#ifndef INCIDENT_H
#define INCIDENT_H

#include "common.h"

// status
const int PENDING = 0, WAITING = 1, DISPATCHED = 2, RESOLVED = 3;

struct Incident {
    int id;
    int type;          // 0 Fire, 1 Medical, 2 Road accident, 3 Security
    int location;
    int severity;      // 1 (minor) to 5 (critical)
    int reportTime;    // simulation minute
    int status;
    int dispatchTime;
    int travel;        // minutes the unit needs to arrive
    int station;       // station of the unit sent, -1 if none
    string unitId;     // "-" if none

    Incident() : id(0), type(0), location(0), severity(1), reportTime(0),
                 status(PENDING), dispatchTime(0), travel(0), station(-1), unitId("-") {}

    int responseTime() const { return (dispatchTime - reportTime) + travel; }
};

inline string incidentTypeName(int t) {
    const string names[4] = { "Fire", "Medical", "Road accident", "Security" };
    return names[t];
}

inline string statusName(int s) {
    const string names[4] = { "Pending", "Waiting", "Dispatched", "Resolved" };
    return names[s];
}

// ---------- Max-heap: highest severity first, then earliest report ----------
class MaxHeap {
    struct Item { int severity, time, id; };
    Item data[MAX_INC];
    int count;

    bool higher(const Item& a, const Item& b) const {
        if (a.severity != b.severity) return a.severity > b.severity;
        if (a.time != b.time) return a.time < b.time;
        return a.id < b.id;
    }
    void swapItems(int i, int j) {
        Item t = data[i];
        data[i] = data[j];
        data[j] = t;
    }
    void siftUp(int i) {
        while (i > 0 && higher(data[i], data[(i - 1) / 2])) {
            swapItems(i, (i - 1) / 2);
            i = (i - 1) / 2;
        }
    }
    void siftDown(int i) {
        while (true) {
            int best = i, l = 2 * i + 1, r = 2 * i + 2;
            if (l < count && higher(data[l], data[best])) best = l;
            if (r < count && higher(data[r], data[best])) best = r;
            if (best == i) return;
            swapItems(i, best);
            i = best;
        }
    }
    void removeAt(int i) {
        count--;
        if (i == count) return;
        data[i] = data[count];
        siftUp(i);
        siftDown(i);
    }
public:
    MaxHeap() : count(0) {}
    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    void push(const Incident& inc) {
        if (count >= MAX_INC) return;
        data[count].severity = inc.severity;
        data[count].time = inc.reportTime;
        data[count].id = inc.id;
        siftUp(count);
        count++;
    }

    int pop() {                      // call only if not empty
        int id = data[0].id;
        removeAt(0);
        return id;
    }

    void remove(int id) {
        for (int i = 0; i < count; i++)
            if (data[i].id == id) { removeAt(i); return; }
    }
};

// ---------- AVL tree of incidents, keyed by ID ----------
class AVLTree {
    struct Node {
        Incident data;
        Node* left;
        Node* right;
        int height;
    };
    Node* root;
    int count;

    static int height(Node* n) { return n ? n->height : 0; }
    static void update(Node* n) {
        int l = height(n->left), r = height(n->right);
        n->height = 1 + (l > r ? l : r);
    }
    static int balance(Node* n) { return n ? height(n->left) - height(n->right) : 0; }

    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }
    static Node* rebalance(Node* n) {
        update(n);
        int b = balance(n);
        if (b > 1) {
            if (balance(n->left) < 0) n->left = rotateLeft(n->left);       // LR
            return rotateRight(n);                                         // LL
        }
        if (b < -1) {
            if (balance(n->right) > 0) n->right = rotateRight(n->right);   // RL
            return rotateLeft(n);                                          // RR
        }
        return n;
    }

    Node* insert(Node* n, const Incident& inc) {
        if (n == NULL) {
            Node* fresh = new Node;
            fresh->data = inc;
            fresh->left = fresh->right = NULL;
            fresh->height = 1;
            count++;
            return fresh;
        }
        if (inc.id < n->data.id) n->left = insert(n->left, inc);
        else if (inc.id > n->data.id) n->right = insert(n->right, inc);
        else return n;               // duplicate ID ignored
        return rebalance(n);
    }

    Node* removeNode(Node* n, int id) {
        if (n == NULL) return NULL;
        if (id < n->data.id) n->left = removeNode(n->left, id);
        else if (id > n->data.id) n->right = removeNode(n->right, id);
        else {
            if (n->left == NULL || n->right == NULL) {
                Node* child = n->left ? n->left : n->right;
                delete n;
                count--;
                return child;
            }
            Node* next = n->right;           // in-order successor
            while (next->left) next = next->left;
            n->data = next->data;
            n->right = removeNode(n->right, next->data.id);
        }
        return rebalance(n);
    }

    static void inorder(Node* n, Incident* out[], int& k) {
        if (n == NULL) return;
        inorder(n->left, out, k);
        out[k++] = &n->data;
        inorder(n->right, out, k);
    }
    static void destroy(Node* n) {
        if (n == NULL) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
    AVLTree(const AVLTree&);
    AVLTree& operator=(const AVLTree&);
public:
    AVLTree() : root(NULL), count(0) {}
    ~AVLTree() { destroy(root); }

    int size() const { return count; }
    void insert(const Incident& inc) { root = insert(root, inc); }
    void remove(int id) { root = removeNode(root, id); }

    Incident* find(int id) {
        Node* n = root;
        while (n) {
            if (id == n->data.id) return &n->data;
            n = (id < n->data.id) ? n->left : n->right;
        }
        return NULL;
    }

    // Fills out[] with records sorted by ID. Returns how many.
    int toArray(Incident* out[]) {
        int k = 0;
        inorder(root, out, k);
        return k;
    }
};

#endif
