/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - VET CAN (BRUTE FORCE)
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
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

// Tinh tong chi phi cua mot hanh trinh khep kin
long long calcDistance(int n, const vector<vector<long long>>& cost,
                       const vector<int>& path, long long& ops) {
    long long sum = 0;
    for (int i = 0; i < n - 1; i++) {
        ops++;
        if (cost[path[i]][path[i + 1]] >= INF) return INF;
        sum += cost[path[i]][path[i + 1]];
    }
    ops++;
    if (cost[path[n - 1]][path[0]] >= INF) return INF;
    sum += cost[path[n - 1]][path[0]];
    return sum;
}

// Quay lui duyet tat ca hoan vi (n - 1)!
void backtrack(int n, const vector<vector<long long>>& cost,
               vector<int>& path, vector<bool>& visited,
               long long& result, vector<int>& bestPath,
               long long& tries, long long& ops) {
    if ((int)path.size() == n) {
        tries++;
        long long total = calcDistance(n, cost, path, ops);
        if (total < result) {
            result = total;
            bestPath = path;
        }
        return;
    }

    for (int i = 1; i < n; i++) {
        ops++; // Dem phep kiem tra dinh da tham hay chua
        if (!visited[i]) {
            visited[i] = true;
            path.push_back(i);

            backtrack(n, cost, path, visited, result, bestPath, tries, ops);

            path.pop_back();
            visited[i] = false;
        }
    }
}

// Goi giai thuat Vet Can
void solveBruteForce(int n, const vector<vector<long long>>& cost,
                     long long& result, vector<int>& bestPath,
                     long long& tries, long long& ops) {
    result = INF;
    bestPath.clear();
    tries = 0;
    ops = 0;

    vector<int> path;
    vector<bool> visited(n, false);
    path.push_back(0);
    visited[0] = true;

    backtrack(n, cost, path, visited, result, bestPath, tries, ops);
    if (!bestPath.empty()) {
        bestPath.push_back(0); // Quay ve thanh pho xuat phat
    }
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
                 long long ops, long long tries) {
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
    cout << "  -> So phep toan co ban: " << ops << " (so hoan vi: " << tries << ")\n\n";
}

int main() {
    _mkdir("results");
    ofstream csv("results/vet_can.csv");
    csv << "algorithm,type,file,n,run1,run2,run3,run4,run5,avgTime_ms,stdDev_ms,ops,result,extra\n";

    // Danh sach 15 file test trong thu muc tests/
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

    cout << "=== VET CAN (BRUTE FORCE O(n!)) - LAP 5 LAN ===\n\n";
    int found = 0;

    for (int idx = 0; idx < 15; idx++) {
        int n = 0;
        vector<vector<long long>> cost;
        if (!readFile(files[idx], n, cost)) continue;
        found++;

        // Vet can chi chay thuc nghiem voi n <= 12 de tranh bung no thoi gian
        if (n > 12) {
            cout << "File: " << files[idx] << " (n = " << n << ") -> Bo qua (n > 12 qua lon cho Vet Can)\n\n";
            continue;
        }

        double times[RUNS];
        long long result = INF;
        long long ops = 0;
        long long tries = 0;
        vector<int> bestPath;

        for (int r = 0; r < RUNS; r++) {
            auto start = chrono::high_resolution_clock::now();
            solveBruteForce(n, cost, result, bestPath, tries, ops);
            auto finish = chrono::high_resolution_clock::now();
            times[r] = chrono::duration<double, milli>(finish - start).count();
        }

        double avgTime = calcMean(times, RUNS);
        double stdDev = calcStdDev(times, RUNS, avgTime);
        printResult(files[idx], n, result, bestPath, avgTime, stdDev, ops, tries);

        csv << "Vet-Can," << types[idx] << "," << files[idx] << "," << n;
        for (int r = 0; r < RUNS; r++) csv << "," << fixed << setprecision(4) << times[r];
        csv << "," << avgTime << "," << stdDev << "," << ops << "," << result << "," << tries << "\n";
    }

    csv.close();
    if (found == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/vet_can.csv\n";
    return 0;
}
