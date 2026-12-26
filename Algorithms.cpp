#include "Algorithms.h"
#include <climits>
#include <algorithm>

int greedyNearestSlot(const std::vector<ParkingSlot>& slots) {
    int best = -1;
    int minimum = INT_MAX;
    for (int i = 0; i < static_cast<int>(slots.size()); ++i) {
        if (!slots[i].occupied && !slots[i].reserved && slots[i].distanceFromEntrance < minimum) {
            minimum = slots[i].distanceFromEntrance;
            best = i;
        }
    }
    return best;
}

static void merge(std::vector<ParkingSlot>& a, int l, int m, int r) {
    std::vector<ParkingSlot> temp;
    int i = l, j = m + 1;
    while (i <= m && j <= r) {
        if (a[i].distanceFromEntrance <= a[j].distanceFromEntrance) temp.push_back(a[i++]);
        else temp.push_back(a[j++]);
    }
    while (i <= m) temp.push_back(a[i++]);
    while (j <= r) temp.push_back(a[j++]);
    for (int k = 0; k < static_cast<int>(temp.size()); ++k) a[l + k] = temp[k];
}

void mergeSortSlots(std::vector<ParkingSlot>& a, int l, int r) {
    if (l >= r) return;
    int m = l + (r - l) / 2;
    mergeSortSlots(a, l, m);
    mergeSortSlots(a, m + 1, r);
    merge(a, l, m, r);
}

int binarySearchSlot(const std::vector<ParkingSlot>& slots, int slotNumber) {
    int low = 0, high = static_cast<int>(slots.size()) - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (slots[mid].slotNumber == slotNumber) return mid;
        if (slots[mid].slotNumber < slotNumber) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

std::vector<int> dijkstraPath(int source, int destination, int& totalDistance) {
    const int N = 7;
    const int graph[N][N] = {
        {0,2,4,0,0,0,0},
        {2,0,1,5,0,0,0},
        {4,1,0,2,7,0,0},
        {0,5,2,0,2,4,0},
        {0,0,7,2,0,1,5},
        {0,0,0,4,1,0,2},
        {0,0,0,0,5,2,0}
    };

    int dist[N], parent[N];
    bool used[N];
    for (int i = 0; i < N; ++i) { dist[i] = INT_MAX; parent[i] = -1; used[i] = false; }
    dist[source] = 0;

    for (int count = 0; count < N - 1; ++count) {
        int u = -1, best = INT_MAX;
        for (int i = 0; i < N; ++i) if (!used[i] && dist[i] < best) { best = dist[i]; u = i; }
        if (u == -1) break;
        used[u] = true;
        for (int v = 0; v < N; ++v) {
            if (!used[v] && graph[u][v] && dist[u] != INT_MAX && dist[u] + graph[u][v] < dist[v]) {
                dist[v] = dist[u] + graph[u][v];
                parent[v] = u;
            }
        }
    }

    totalDistance = dist[destination];
    std::vector<int> path;
    if (dist[destination] == INT_MAX) return path;
    for (int v = destination; v != -1; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return path;
}
