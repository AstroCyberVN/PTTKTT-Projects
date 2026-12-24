/*
 * ============================================================================
 * CHUONG TRINH SINH DU LIEU KIEM THU CHO BAI TOAN TSP (DE 2)
 * ============================================================================
 * - Tao thu muc tests/ gom 15 file:
 *   + input_1.txt .. input_10.txt: ma tran ngau nhien doi xung (n = 5..20)
 *   + worst_1.txt .. worst_5.txt: truong hop xau nhat cho Nhanh can (Star Decoy)
 * - Ho tro chay:
 *   + Bam dup (khong tham so): dung seed theo thoi gian thuc, cho nhan Enter.
 *   + Chay dong lenh voi "--seed 42": dung seed co dinh de tai lap bao cao.
 * ============================================================================
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <direct.h>

using namespace std;

// Ghi ma tran chi phi n x n ra file
void writeMatrix(const string& fileName, int n, const vector<vector<int>>& cost) {
    ofstream fout(fileName.c_str());
    if (!fout.is_open()) {
        cout << "Loi: Khong the tao file " << fileName << "\n";
        return;
    }

    fout << n << "\n";
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            fout << cost[i][j];
            if (j + 1 < n) fout << " ";
        }
        fout << "\n";
    }
    fout.close();
}

// Sinh ma tran ngau nhien doi xung (trong so 10..100)
void genRandom(const string& fileName, int n) {
    vector<vector<int>> cost(n, vector<int>(n, 0));
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int w = 10 + rand() % 91; // Ngau nhien tu 10 den 100
            cost[i][j] = w;
            cost[j][i] = w;
        }
    }
    writeMatrix(fileName, n, cost);
}

// Sinh truong hop xau nhat cho Nhanh Can (Star Decoy):
// Moi dinh i >= 1 noi voi dinh 0 co chi phi nho (10), nen minEdge[i] = 10.
// Tuy nhien chu trinh chi duoc dung 2 canh noi voi 0, cac canh con lai ton ~100,
// khien can duoi luon nho hon OPT cho den do sau gan cuoi -> it cat tia.
void genWorstCase(const string& fileName, int n) {
    vector<vector<int>> cost(n, vector<int>(n, 0));
    for (int i = 1; i < n; i++) {
        cost[0][i] = 10;
        cost[i][0] = 10;
    }
    for (int i = 1; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            int w = 100 + ((i * 7 + j * 13) % 10);
            cost[i][j] = w;
            cost[j][i] = w;
        }
    }
    writeMatrix(fileName, n, cost);
}

int main(int argc, char* argv[]) {
    bool useFixedSeed = false;
    unsigned int seed = (unsigned int)time(0);

    // Kiem tra co tham so --seed <so> tu dong lenh hay khong
    for (int i = 1; i + 1 < argc; i++) {
        if (string(argv[i]) == "--seed") {
            seed = (unsigned int)atoi(argv[i + 1]);
            useFixedSeed = true;
        }
    }
    srand(seed);

    // Tao thu muc tests/ (bo qua neu da ton tai)
    _mkdir("tests");

    int randomSizes[10] = {5, 6, 8, 10, 12, 14, 15, 16, 18, 20};
    for (int i = 0; i < 10; i++) {
        string fileName = "tests/input_" + to_string(i + 1) + ".txt";
        genRandom(fileName, randomSizes[i]);
        cout << "Da tao: " << fileName << " (n = " << randomSizes[i] << ")\n";
    }

    int worstSizes[5] = {6, 8, 10, 11, 12};
    for (int i = 0; i < 5; i++) {
        string fileName = "tests/worst_" + to_string(i + 1) + ".txt";
        genWorstCase(fileName, worstSizes[i]);
        cout << "Da tao: " << fileName << " (n = " << worstSizes[i] << ", worst-case)\n";
    }

    cout << "Hoan thanh tao 15 file test trong thu muc 'tests'!\n";
    if (!useFixedSeed) {
        cout << "\nNhan Enter de thoat...";
        cin.get();
    }
    return 0;
}
