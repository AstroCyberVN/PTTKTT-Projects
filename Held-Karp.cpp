/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - QUY HOACH DONG HELD-KARP
 * ============================================================================
 * Y tuong: dp[matBinh][thanhPho] la chi phi nho nhat khi bat dau o 0,
 * da di qua cac thanh pho trong matBinh va dang dung tai thanhPho.
 * matBinh la so nguyen ma bit thu i bang 1 neu da di qua thanh pho i.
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

const long long VO_CUC = 1000000000000000LL;
const int SO_LAN_CHAY = 5;
const int GIOI_HAN_MS = 1000;

// Ma tran chi phi doc tu file test
struct MaTran {
    int soThanhPho;
    vector<vector<long long>> chiPhi;
};

// Ket qua giai bai toan
struct KetQua {
    long long chiPhiNhoNhat;
    vector<int> hanhTrinh;
    long long soPhepToan;
    long long giaTriThem; // cot "them" trong CSV: de bang 0
    bool quaThoiGian;     // true neu bi ngat vi chay qua gioi han
};

// Ket qua sau khi do thoi gian chay nhieu lan
struct KetQuaDo {
    vector<double> cacLanChay;
    double trungBinh;
    double doLechChuan;
    KetQua ketQua;
    bool biNgat; // true neu bi ngat vi chay qua gioi han
};

// Quan ly viec doc file test va ghi ket qua ra CSV
class DocTep {
public:
    // Danh sach 15 file test: 10 file random, 5 file worst
    static vector<string> danhSachTep() {
        vector<string> ds;
        for (int i = 1; i <= 10; i++)
            ds.push_back("tests/input_" + to_string(i) + ".txt");
        for (int i = 1; i <= 5; i++)
            ds.push_back("tests/worst_" + to_string(i) + ".txt");
        return ds;
    }

    // Loai cua file test: 10 file dau la "random", 5 file sau la "worst"
    static string loaiTep(int viTri) {
        if (viTri < 10) return "random";
        return "worst";
    }

    // Doc ma tran chi phi tu file
    static bool docMaTran(const string& tenTep, MaTran& maTran) {
        ifstream tep(tenTep.c_str());
        if (!tep.is_open()) return false;
        if (!(tep >> maTran.soThanhPho)) return false;

        int n = maTran.soThanhPho;
        if (n <= 1 || n > 22) return false;

        maTran.chiPhi.assign(n, vector<long long>(n, VO_CUC));
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                long long trongSo;
                tep >> trongSo;
                if (i == j) maTran.chiPhi[i][j] = 0;
                else if (trongSo > 0) maTran.chiPhi[i][j] = trongSo;
            }
        }
        return true;
    }

    // Mo file CSV va ghi dong tieu de
    static bool moTepCSV(const string& tenTep, ofstream& tep) {
        tep.open(tenTep.c_str());
        if (!tep.is_open()) return false;

        tep << "thuatToan,loai,tenFile,soThanhPho,lan1,lan2,lan3,lan4,lan5,"
               "trungBinh_ms,doLechChuan_ms,soPhepToan,ketQua,them\n";
        return true;
    }

    // Ghi mot dong ket qua vao file CSV
    static void ghiDongCSV(ofstream& tep, const string& tenThuatToan,
                           const string& loai, const string& tenTep,
                           int soThanhPho, const KetQuaDo& kq) {
        tep << tenThuatToan << "," << loai << "," << tenTep << "," << soThanhPho;
        for (int i = 0; i < (int)kq.cacLanChay.size(); i++)
            tep << "," << fixed << setprecision(4) << kq.cacLanChay[i];
        tep << "," << kq.trungBinh << "," << kq.doLechChuan << ","
            << kq.ketQua.soPhepToan << "," << kq.ketQua.chiPhiNhoNhat << ","
            << kq.ketQua.giaTriThem << "\n";
    }
};

// Giai bai toan TSP bang Quy hoach dong Held-Karp
class HeldKarp {
public:
    HeldKarp(const MaTran& duLieu, int gioiHan)
        : maTran(duLieu), soThanhPho(duLieu.soThanhPho),
          soMatBinh(1 << duLieu.soThanhPho),
          dp(soMatBinh, vector<long long>(duLieu.soThanhPho, VO_CUC)),
          truoc(soMatBinh, vector<int>(duLieu.soThanhPho, -1)),
          soPhepToan(0), gioiHanMs(gioiHan), soLanKiemTra(0), quaThoiGian(false) {}

    KetQua giai() {
        batDau = chrono::high_resolution_clock::now();
        dp[1][0] = 0; // bat dau o thanh pho 0, matBinh chi co bit 0

        // Dien bang dp: tu matBinh hien tai mo rong sang thanh pho chua tham
        for (int matBinh = 1; matBinh < soMatBinh; matBinh++) {
            if (hetGio()) return taoKetQua(VO_CUC, vector<int>());
            if ((matBinh & 1) == 0) continue; // luon phai chua thanh pho 0

            for (int tu = 0; tu < soThanhPho; tu++) {
                if (dp[matBinh][tu] >= VO_CUC) continue;

                for (int den = 0; den < soThanhPho; den++) {
                    soPhepToan++; // dem phep kiem tra va chuyen trang thai
                    if (matBinh & (1 << den)) continue; // thanh pho den da di qua
                    if (maTran.chiPhi[tu][den] >= VO_CUC) continue;

                    int matBinhMoi = matBinh | (1 << den);
                    long long chiPhiMoi = dp[matBinh][tu] + maTran.chiPhi[tu][den];
                    if (chiPhiMoi < dp[matBinhMoi][den]) {
                        dp[matBinhMoi][den] = chiPhiMoi;
                        truoc[matBinhMoi][den] = tu; // luu de truy vet sau
                    }
                }
            }
        }

        // Chon thanh pho cuoi de tro ve thanh pho 0
        int matBinhDayDu = soMatBinh - 1;
        long long chiPhiNhoNhat = VO_CUC;
        int thanhPhoCuoi = -1;
        for (int u = 1; u < soThanhPho; u++) {
            soPhepToan++;
            if (dp[matBinhDayDu][u] >= VO_CUC) continue;
            if (maTran.chiPhi[u][0] >= VO_CUC) continue;
            long long tong = dp[matBinhDayDu][u] + maTran.chiPhi[u][0];
            if (tong < chiPhiNhoNhat) {
                chiPhiNhoNhat = tong;
                thanhPhoCuoi = u;
            }
        }

        vector<int> hanhTrinh;
        if (thanhPhoCuoi != -1) hanhTrinh = truyHanhTrinh(thanhPhoCuoi);
        return taoKetQua(chiPhiNhoNhat, hanhTrinh);
    }

private:
    const MaTran& maTran;
    int soThanhPho;
    int soMatBinh;
    vector<vector<long long>> dp;
    vector<vector<int>> truoc; // truoc[matBinh][u] la thanh pho dung truoc u
    long long soPhepToan;
    double gioiHanMs;
    chrono::high_resolution_clock::time_point batDau;
    long long soLanKiemTra;
    bool quaThoiGian;

    KetQua taoKetQua(long long chiPhiNhoNhat, const vector<int>& hanhTrinh) {
        KetQua kq;
        kq.chiPhiNhoNhat = chiPhiNhoNhat;
        kq.hanhTrinh = hanhTrinh;
        kq.soPhepToan = soPhepToan;
        kq.giaTriThem = 0;
        kq.quaThoiGian = quaThoiGian;
        return kq;
    }

    // Cu 100000 lan goi moi xem dong ho mot lan cho do ton thoi gian
    bool hetGio() {
        soLanKiemTra++;
        if (soLanKiemTra < 100000) return quaThoiGian;
        soLanKiemTra = 0;
        auto bayGio = chrono::high_resolution_clock::now();
        double daChay = chrono::duration<double, milli>(bayGio - batDau).count();
        if (daChay > gioiHanMs) quaThoiGian = true;
        return quaThoiGian;
    }

    // Di nguoc theo mang "truoc" tu thanh pho cuoi ve thanh pho 0
    vector<int> truyHanhTrinh(int thanhPhoCuoi) {
        vector<int> duong;
        int matBinh = soMatBinh - 1;
        int u = thanhPhoCuoi;
        while (u != -1) {
            duong.push_back(u);
            int uTruoc = truoc[matBinh][u];
            matBinh ^= (1 << u); // bo bit cua u khoi tap da tham
            u = uTruoc;
        }
        // Dao nguoc de duoc thu tu xuat phat tu 0, sau do them 0 de khep kin
        vector<int> hanhTrinh;
        for (int i = (int)duong.size() - 1; i >= 0; i--)
            hanhTrinh.push_back(duong[i]);
        hanhTrinh.push_back(0);
        return hanhTrinh;
    }
};

// Do thoi gian, tinh thong ke va in ket qua
class ThongKe {
public:
    // Chay Held-Karp nhieu lan va do thoi gian moi lan
    static KetQuaDo doNhieuLan(const MaTran& maTran, int soLan = SO_LAN_CHAY) {
        KetQuaDo kq;
        kq.biNgat = false;
        for (int lan = 0; lan < soLan; lan++) {
            auto batDau = chrono::high_resolution_clock::now();
            HeldKarp baiGiai(maTran, GIOI_HAN_MS);
            KetQua ketQua = baiGiai.giai();
            auto ketThuc = chrono::high_resolution_clock::now();

            double thoiGian = chrono::duration<double, milli>(ketThuc - batDau).count();
            kq.cacLanChay.push_back(thoiGian);
            kq.ketQua = ketQua;

            // Neu lan nay bi ngat thi khong chay tiep cac lan con lai
            if (ketQua.quaThoiGian) {
                kq.biNgat = true;
                break;
            }
        }
        if (kq.biNgat) {
            kq.trungBinh = 0;
            kq.doLechChuan = 0;
            return kq;
        }
        kq.trungBinh = tinhTrungBinh(kq.cacLanChay);
        kq.doLechChuan = tinhDoLechChuan(kq.cacLanChay, kq.trungBinh);
        return kq;
    }

    // In ket qua ra man hinh
    static void inKetQua(const string& tenTep, int soThanhPho,
                         const KetQuaDo& kq, const string& moTaThem) {
        cout << "File: " << tenTep << " (n = " << soThanhPho << ")\n";
        if (kq.ketQua.chiPhiNhoNhat >= VO_CUC || kq.ketQua.hanhTrinh.empty()) {
            cout << "  -> Khong tim thay hanh trinh hop le!\n\n";
            return;
        }

        cout << "  -> Chi phi toi uu: " << kq.ketQua.chiPhiNhoNhat << "\n";
        cout << "  -> Hanh trinh: ";
        for (int i = 0; i < (int)kq.ketQua.hanhTrinh.size(); i++) {
            if (i > 0) cout << " -> ";
            cout << (kq.ketQua.hanhTrinh[i] + 1);
        }
        cout << "\n";
        cout << fixed << setprecision(4);
        cout << "  -> Thoi gian TB (5 lan): " << kq.trungBinh
             << " +/- " << kq.doLechChuan << " ms\n";
        cout << "  -> So phep toan co ban: " << kq.ketQua.soPhepToan;
        if (!moTaThem.empty()) cout << " " << moTaThem;
        cout << "\n\n";
    }

private:
    // Tinh gia tri trung binh
    static double tinhTrungBinh(const vector<double>& cacSo) {
        double tong = 0;
        for (int i = 0; i < (int)cacSo.size(); i++) tong += cacSo[i];
        return tong / cacSo.size();
    }

    // Tinh do lech chuan mau
    static double tinhDoLechChuan(const vector<double>& cacSo, double trungBinh) {
        if (cacSo.size() <= 1) return 0;
        double tongBinhPhuong = 0;
        for (int i = 0; i < (int)cacSo.size(); i++) {
            double lech = cacSo[i] - trungBinh;
            tongBinhPhuong += lech * lech;
        }
        return sqrt(tongBinhPhuong / (cacSo.size() - 1));
    }
};

int main() {
    _mkdir("results");
    ofstream tepCSV;
    if (!DocTep::moTepCSV("results/held_karp.csv", tepCSV)) return 1;

    cout << "=== QUY HOACH DONG HELD-KARP (O(n^2 * 2^n)) - LAP 5 LAN ===\n\n";
    int soTepDocDuoc = 0;
    vector<string> danhSach = DocTep::danhSachTep();

    for (int i = 0; i < (int)danhSach.size(); i++) {
        string tenTep = danhSach[i];
        MaTran maTran;
        if (!DocTep::docMaTran(tenTep, maTran)) continue;
        soTepDocDuoc++;

        int n = maTran.soThanhPho;
        KetQuaDo kq = ThongKe::doNhieuLan(maTran);
        if (kq.biNgat) {
            cout << "File: " << tenTep << " (n = " << n
                 << ") -> Bo qua (chay qua gioi han " << GIOI_HAN_MS << " ms)\n\n";
            continue;
        }
        ThongKe::inKetQua(tenTep, n, kq, "");
        DocTep::ghiDongCSV(tepCSV, "Held-Karp", DocTep::loaiTep(i), tenTep, n, kq);
    }

    tepCSV.close();
    if (soTepDocDuoc == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/held_karp.csv\n";
    return 0;
}
