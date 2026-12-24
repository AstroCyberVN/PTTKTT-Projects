/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - NHANH CAN (BRANCH AND BOUND)
 * ============================================================================
 * 1. Y tuong cot loi:
 *    - Ket hop duyet quay lui theo chieu sau voi can duoi (lower bound) de
 *      cat tia cac nhanh khong co kha nang cai thien ky luc result hien tai.
 *
 * 2. Cach hoat dong:
 *    - Tien xu ly: tim minEdge[i] la canh di ra nho nhat cua moi dinh i.
 *    - Tai dinh u, sap xep cac dinh ke chua tham theo chi phi tang dan de
 *      som dat duoc hanh trinh tot, giup cat tia manh hon o cac nhanh sau.
 *    - Tinh can duoi khi di sang v:
 *        bound = curCost + cost[u][v] + remainMin
 *      Neu bound >= result thi cat tia (bo qua nhanh con).
 *
 * 3. Do phuc tap:
 *    - Thoi gian: Truong hop xau nhat O(n!) (khi can duoi khong cat tia duoc,
 *      vi du ma tran Star Decoy); truong hop tot nhat Omega(n^2) (tim thay
 *      nghiem toi uu ngay nhanh dau va cat tia toan bo cac nhanh con lai).
 *    - Khong gian: Theta(n) cho mang visited, path va ngan xep de quy.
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
    if (n <= 1) return false;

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

// Ham de quy Nhanh Can
void backtrack(int n, int u, int count, long long curCost, long long remainMin,
               const vector<vector<long long>>& cost, const vector<long long>& minEdge,
               vector<bool>& visited, vector<int>& path,
               long long& result, vector<int>& bestPath,
               long long& ops, long long& pruned) {
    if (count == n) {
        ops++;
        if (cost[u][0] < INF) {
            long long total = curCost + cost[u][0];
            if (total < result) {
                result = total;
                bestPath = path;
                bestPath.push_back(0);
            }
        }
        return;
    }

    // Gom cac dinh chua tham roi sap xep theo chi phi canh tang dan
    vector<pair<long long, int>> nextNodes;
    for (int v = 0; v < n; v++) {
        ops++;
        if (!visited[v] && cost[u][v] < INF) {
            nextNodes.push_back(make_pair(cost[u][v], v));
        }
    }
    sort(nextNodes.begin(), nextNodes.end());

    long long nextRemainMin = remainMin - minEdge[u];

    for (int i = 0; i < (int)nextNodes.size(); i++) {
        long long w = nextNodes[i].first;
        int v = nextNodes[i].second;

        ops++; // Dem phep tinh va so sanh can duoi
        long long newCost = curCost + w;
        long long bound = newCost + nextRemainMin;

        // Cat tia neu can duoi >= ket qua tot nhat hien tai
        if (bound >= result) {
            pruned++;
            continue;
        }

        visited[v] = true;
        path.push_back(v);

        backtrack(n, v, count + 1, newCost, nextRemainMin,
                  cost, minEdge, visited, path, result, bestPath, ops, pruned);

        path.pop_back();
        visited[v] = false;
    }
}

// Khoi tao can duoi ban dau va goi Nhanh Can
void solveBranchBound(int n, const vector<vector<long long>>& cost,
                      long long& result, vector<int>& bestPath,
                      long long& ops, long long& pruned) {
    result = INF;
    bestPath.clear();
    ops = 0;
    pruned = 0;

    vector<long long> minEdge(n, INF);
    long long initMinSum = 0;

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            ops++;
            if (i != j && cost[i][j] < minEdge[i]) {
                minEdge[i] = cost[i][j];
            }
        }
        if (minEdge[i] >= INF) return;
        initMinSum += minEdge[i];
    }

    vector<bool> visited(n, false);
    vector<int> path;
    visited[0] = true;
    path.push_back(0);

    backtrack(n, 0, 1, 0, initMinSum,
              cost, minEdge, visited, path, result, bestPath, ops, pruned);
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
                 const vector<int>& bestPath, double avgTime, double stdDev,
                 long long ops, long long pruned) {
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
    cout << "  -> So phep toan co ban: " << ops << " (so nhanh cat tia: " << pruned << ")\n\n";
}

int main() {
    _mkdir("results");
    ofstream csv("results/nhanh_can.csv");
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

    cout << "=== NHANH CAN (BRANCH AND BOUND) - LAP 5 LAN ===\n\n";
    int found = 0;

    for (int idx = 0; idx < 15; idx++) {
        int n = 0;
        vector<vector<long long>> cost;
        if (!readFile(files[idx], n, cost)) continue;
        found++;

        double times[RUNS];
        long long result = INF;
        long long ops = 0;
        long long pruned = 0;
        vector<int> bestPath;

        for (int r = 0; r < RUNS; r++) {
            auto start = chrono::high_resolution_clock::now();
            solveBranchBound(n, cost, result, bestPath, ops, pruned);
            auto finish = chrono::high_resolution_clock::now();
            times[r] = chrono::duration<double, milli>(finish - start).count();
        }

        double avgTime = calcMean(times, RUNS);
        double stdDev = calcStdDev(times, RUNS, avgTime);
        printResult(files[idx], n, result, bestPath, avgTime, stdDev, ops, pruned);

        csv << "Nhanh-Can," << types[idx] << "," << files[idx] << "," << n;
        for (int r = 0; r < RUNS; r++) csv << "," << fixed << setprecision(4) << times[r];
        csv << "," << avgTime << "," << stdDev << "," << ops << "," << result << "," << pruned << "\n";
    }

    csv.close();
    if (found == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/nhanh_can.csv\n";
    return 0;
}
