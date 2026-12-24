/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - QUY HOACH DONG HELD-KARP
 * ============================================================================
 * 1. Y tuong cot loi:
 *    - Luu ket qua toi uu cua tung bai toan con vao bang dp[mask][u]:
 *      chi phi nho nhat di tu dinh 0, qua tap dinh trong mask, ket thuc tai u.
 *    - mask la so nguyen n bit (bit thu i = 1 nghia la da tham thanh pho i).
 *
 * 2. Cach hoat dong:
 *    - Khoi tao: dp[1][0] = 0 (bat dau tai thanh pho 1 - chi so 0).
 *    - Duyet mask tu 1 den (2^n - 1); voi moi u trong mask, thu mo rong sang
 *      dinh v chua co trong mask va cap nhat dp[mask | (1 << v)][v].
 *    - Khi mask day du (2^n - 1), chon dinh cuoi u != 0 co dp + cost[u][0]
 *      nho nhat roi truy vet nguoc qua mang parent.
 *
 * 3. Do phuc tap:
 *    - Thoi gian: O(n^2 * 2^n), Theta(n^2 * 2^n), Omega(n^2 * 2^n) — duyet
 *      toan bo 2^(n-1) tap con co dinh 0, moi tap xet O(n^2) cap (u, v).
 *    - Khong gian: Theta(n * 2^n) cho bang dp va bang truy vet parent.
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <iomanip>
#include <direct.h>

using namespace std;

const long long INF = 1000000000000000LL;
const int RUNS = 5;

// Doc du lieu ma tran chi phi n x n tu file
bool readFile(const string& fileName, int& n, vector<vector<long long>>& cost) {
    ifstream fin(fileName.c_str());
    if (!fin.is_open()) return false;

    fin >> n;
    if (n <= 1 || n > 22) return false;

    cost.assign(n, vector<long long>(n, INF));
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            long long w;
            fin >> w;
            if (i == j) {
                cost[i][j] = 0;
            } else if (w > 0) {
                cost[i][j] = w;
            }
        }
    }
    fin.close();
    return true;
}

// Giai TSP bang Quy hoach dong Held-Karp
void solveHeldKarp(int n, const vector<vector<long long>>& cost,
                   long long& result, vector<int>& bestPath, long long& ops) {
    int totalMasks = 1 << n;
    vector<vector<long long>> dp(totalMasks, vector<long long>(n, INF));
    vector<vector<int>> parent(totalMasks, vector<int>(n, -1));

    ops = 0;
    dp[1][0] = 0;

    for (int mask = 1; mask < totalMasks; mask++) {
        if ((mask & 1) == 0) continue; // Chi xet tap chua dinh xuat phat 0

        for (int u = 0; u < n; u++) {
            if (dp[mask][u] >= INF) continue;

            for (int v = 0; v < n; v++) {
                ops++; // Dem phep kiem tra va chuyen trang thai
                if ((mask & (1 << v)) != 0) continue;
                if (cost[u][v] >= INF) continue;

                int nextMask = mask | (1 << v);
                long long newCost = dp[mask][u] + cost[u][v];
                if (newCost < dp[nextMask][v]) {
                    dp[nextMask][v] = newCost;
                    parent[nextMask][v] = u;
                }
            }
        }
    }

    int fullMask = totalMasks - 1;
    result = INF;
    int lastNode = -1;

    for (int u = 1; u < n; u++) {
        ops++;
        if (dp[fullMask][u] >= INF || cost[u][0] >= INF) continue;
        long long total = dp[fullMask][u] + cost[u][0];
        if (total < result) {
            result = total;
            lastNode = u;
        }
    }

    bestPath.clear();
    if (lastNode == -1) return;

    // Truy vet nguoc tu lastNode ve 0
    int curMask = fullMask;
    int u = lastNode;
    while (u != -1) {
        bestPath.push_back(u);
        int prev = parent[curMask][u];
        curMask ^= (1 << u);
        u = prev;
    }
    reverse(bestPath.begin(), bestPath.end());
    bestPath.push_back(0);
}

// Tinh gia tri trung binh
double calcMean(const double times[], int count) {
    double sum = 0;
    for (int i = 0; i < count; i++) sum += times[i];
    return sum / count;
}

// Tinh do lech chuan mau
double calcStdDev(const double times[], int count, double avgTime) {
    if (count <= 1) return 0;
    double sumSq = 0;
    for (int i = 0; i < count; i++) {
        double diff = times[i] - avgTime;
        sumSq += diff * diff;
    }
    return sqrt(sumSq / (count - 1));
}

// In ket qua ra man hinh
void printResult(const string& fileName, int n, long long result,
                 const vector<int>& bestPath, double avgTime, double stdDev, long long ops) {
    cout << "File: " << fileName << " (n = " << n << ")\n";
    if (result >= INF || bestPath.empty()) {
        cout << "  -> Khong tim thay hanh trinh hop le!\n\n";
        return;
    }
    cout << "  -> Chi phi toi uu: " << result << "\n";
    cout << "  -> Hanh trinh: ";
    for (int i = 0; i < (int)bestPath.size(); i++) {
        cout << (bestPath[i] + 1);
        if (i + 1 < (int)bestPath.size()) cout << " -> ";
    }
    cout << "\n";
    cout << fixed << setprecision(4);
    cout << "  -> Thoi gian TB (5 lan): " << avgTime << " +/- " << stdDev << " ms\n";
    cout << "  -> So phep toan co ban: " << ops << "\n\n";
}

int main() {
    _mkdir("results");
    ofstream csv("results/held_karp.csv");
    csv << "algorithm,type,file,n,run1,run2,run3,run4,run5,avgTime_ms,stdDev_ms,ops,result,extra\n";

    string files[15];
    string types[15];
    for (int i = 0; i < 10; i++) {
        files[i] = "tests/input_" + to_string(i + 1) + ".txt";
        types[i] = "random";
    }
    for (int i = 0; i < 5; i++) {
        files[10 + i] = "tests/worst_" + to_string(i + 1) + ".txt";
        types[10 + i] = "worst";
    }

    cout << "=== QUY HOACH DONG HELD-KARP (O(n^2 * 2^n)) - LAP 5 LAN ===\n\n";
    int found = 0;

    for (int idx = 0; idx < 15; idx++) {
        int n = 0;
        vector<vector<long long>> cost;
        if (!readFile(files[idx], n, cost)) continue;
        found++;

        double times[RUNS];
        long long result = INF;
        long long ops = 0;
        vector<int> bestPath;

        for (int r = 0; r < RUNS; r++) {
            auto start = chrono::high_resolution_clock::now();
            solveHeldKarp(n, cost, result, bestPath, ops);
            auto finish = chrono::high_resolution_clock::now();
            times[r] = chrono::duration<double, milli>(finish - start).count();
        }

        double avgTime = calcMean(times, RUNS);
        double stdDev = calcStdDev(times, RUNS, avgTime);
        printResult(files[idx], n, result, bestPath, avgTime, stdDev, ops);

        csv << "Held-Karp," << types[idx] << "," << files[idx] << "," << n;
        for (int r = 0; r < RUNS; r++) csv << "," << fixed << setprecision(4) << times[r];
        csv << "," << avgTime << "," << stdDev << "," << ops << "," << result << ",0\n";
    }

    csv.close();
    if (found == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/held_karp.csv\n";
    return 0;
}
