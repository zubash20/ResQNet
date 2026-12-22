// report.h - insertion sort, selection sort, binary search
#ifndef REPORT_H
#define REPORT_H

#include "dispatch.h"

struct ResponseRow { int id; int response; };
struct StationRow { int station; int calls; int totalTime; };

inline void insertionSort(ResponseRow a[], int n) {
    for (int i = 1; i < n; i++) {
        ResponseRow key = a[i];
        int j = i - 1;
        while (j >= 0 && a[j].response > key.response) {
            a[j + 1] = a[j];
            j--;
        }
        a[j + 1] = key;
    }
}

// Binary search: index of the first row with response >= target.
inline int lowerBound(const ResponseRow a[], int n, int target) {
    int low = 0, high = n;
    while (low < high) {
        int mid = (low + high) / 2;
        if (a[mid].response < target) low = mid + 1;
        else high = mid;
    }
    return low;
}

// Fastest average first. Cross-multiplying avoids decimals.
inline void selectionSort(StationRow a[], int n) {
    for (int i = 0; i < n - 1; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++)
            if (a[j].totalTime * a[best].calls < a[best].totalTime * a[j].calls) best = j;
        StationRow t = a[i];
        a[i] = a[best];
        a[best] = t;
    }
}

inline void showReports(System& sys) {
    Incident* all[MAX_INC];
    int n = sys.records.toArray(all);

    ResponseRow rows[MAX_INC];
    int m = 0;
    int calls[MAX_LOC], total[MAX_LOC];
    for (int i = 0; i < MAX_LOC; i++) calls[i] = total[i] = 0;

    for (int i = 0; i < n; i++)
        if (all[i]->status == DISPATCHED || all[i]->status == RESOLVED) {
            rows[m].id = all[i]->id;
            rows[m].response = all[i]->responseTime();
            m++;
            calls[all[i]->station]++;
            total[all[i]->station] += all[i]->responseTime();
        }

    if (m == 0) { cout << "  No dispatched incidents yet.\n"; return; }

    insertionSort(rows, m);
    cout << "\n  Response times (fastest first)\n";
    for (int i = 0; i < m; i++)
        cout << "    incident #" << rows[i].id << " : " << rows[i].response << " min\n";

    StationRow st[MAX_LOC];
    int s = 0;
    for (int i = 0; i < sys.map.n; i++)
        if (calls[i] > 0) {
            st[s].station = i;
            st[s].calls = calls[i];
            st[s].totalTime = total[i];
            s++;
        }
    selectionSort(st, s);
    cout << "\n  Station ranking (by average response)\n";
    for (int i = 0; i < s; i++) {
        int tenths = st[i].totalTime * 10 / st[i].calls;
        cout << "    " << i + 1 << ". " << sys.map.names[st[i].station] << " : "
             << tenths / 10 << "." << tenths % 10 << " min over " << st[i].calls << " call(s)\n";
    }

    int limit = readInt("\n  Show incidents that took at least how many minutes? ", 0, 100000);
    int start = lowerBound(rows, m, limit);
    if (start == m) cout << "    None.\n";
    for (int i = start; i < m; i++)
        cout << "    incident #" << rows[i].id << " : " << rows[i].response << " min\n";
}

#endif
