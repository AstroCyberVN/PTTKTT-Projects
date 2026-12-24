/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - VET CAN (BRUTE FORCE)
 * ============================================================================
 * Y tuong: thu moi cach sap xep (hoan vi) cac thanh pho, tinh chi phi tung
 * hanh trinh roi chon hanh trinh re nhat.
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
    long long giaTriThem; // cot "them" trong CSV: so hoan vi da xet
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
        if (n <= 1) return false;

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

// Giai bai toan TSP bang Vet Can (duyet toan bo hoan vi)
class VetCan {
public:
    VetCan(const MaTran& duLieu, int gioiHan)
        : maTran(duLieu), soThanhPho(duLieu.soThanhPho),
          daDiQua(duLieu.soThanhPho, false),
          chiPhiTotNhat(VO_CUC), soPhepToan(0), soHoanVi(0),
          gioiHanMs(gioiHan), soLanKiemTra(0), quaThoiGian(false) {
        hanhTrinh.push_back(0); // xuat phat tu thanh pho 0
        daDiQua[0] = true;
    }

    KetQua giai() {
        batDau = chrono::high_resolution_clock::now();
        timHanhTrinh();

        // Noi lai thanh pho dau de hanh trinh khep kin
        if (!hanhTrinhTotNhat.empty()) hanhTrinhTotNhat.push_back(0);

        KetQua kq;
        kq.chiPhiNhoNhat = chiPhiTotNhat;
        kq.hanhTrinh = hanhTrinhTotNhat;
        kq.soPhepToan = soPhepToan;
        kq.giaTriThem = soHoanVi;
        kq.quaThoiGian = quaThoiGian;
        return kq;
    }

private:
    const MaTran& maTran;
    int soThanhPho;
    vector<bool> daDiQua;
    vector<int> hanhTrinh;
    vector<int> hanhTrinhTotNhat;
    long long chiPhiTotNhat;
    long long soPhepToan;
    long long soHoanVi;
    double gioiHanMs;
    chrono::high_resolution_clock::time_point batDau;
    long long soLanKiemTra;
    bool quaThoiGian;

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

    // Tinh tong chi phi cua hanh trinh hien tai (da khep kin ve thanh pho 0)
    long long tinhTongChiPhi() {
        long long tong = 0;
        for (int i = 0; i < soThanhPho; i++) {
            soPhepToan++;
            int tu = hanhTrinh[i];
            int den = hanhTrinh[(i + 1) % soThanhPho];
            long long trongSo = maTran.chiPhi[tu][den];
            if (trongSo >= VO_CUC) return VO_CUC;
            tong += trongSo;
        }
        return tong;
    }

    // De quy: thu di tiep den cac thanh pho chua tham
    void timHanhTrinh() {
        if (hetGio()) return; // bi ngat vi chay qua gioi han

        if ((int)hanhTrinh.size() == soThanhPho) {
            soHoanVi++;
            long long tong = tinhTongChiPhi();
            if (tong < chiPhiTotNhat) {
                chiPhiTotNhat = tong;
                hanhTrinhTotNhat = hanhTrinh;
            }
            return;
        }

        for (int thanhPho = 1; thanhPho < soThanhPho; thanhPho++) {
            soPhepToan++; // dem phep kiem tra thanh pho da di qua chua
            if (daDiQua[thanhPho]) continue;

            daDiQua[thanhPho] = true;
            hanhTrinh.push_back(thanhPho);

            timHanhTrinh();

            hanhTrinh.pop_back();
            daDiQua[thanhPho] = false;
        }
    }
};

// Do thoi gian, tinh thong ke va in ket qua
class ThongKe {
public:
    // Chay Vet Can nhieu lan va do thoi gian moi lan
    static KetQuaDo doNhieuLan(const MaTran& maTran, int soLan = SO_LAN_CHAY) {
        KetQuaDo kq;
        kq.biNgat = false;
        for (int lan = 0; lan < soLan; lan++) {
            auto batDau = chrono::high_resolution_clock::now();
            VetCan baiGiai(maTran, GIOI_HAN_MS);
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
    if (!DocTep::moTepCSV("results/vet_can.csv", tepCSV)) return 1;

    cout << "=== VET CAN (BRUTE FORCE O(n!)) - LAP 5 LAN ===\n\n";
    int soTepDocDuoc = 0;
    vector<string> danhSach = DocTep::danhSachTep();

    for (int i = 0; i < (int)danhSach.size(); i++) {
        string tenTep = danhSach[i];
        MaTran maTran;
        if (!DocTep::docMaTran(tenTep, maTran)) continue;
        soTepDocDuoc++;

        int n = maTran.soThanhPho;
        // Vet can chi chay thuc nghiem voi n <= 12 de tranh bung no thoi gian
        if (n > 12) {
            cout << "File: " << tenTep << " (n = " << n
                 << ") -> Bo qua (n > 12 qua lon cho Vet Can)\n\n";
            continue;
        }

        KetQuaDo kq = ThongKe::doNhieuLan(maTran);
        if (kq.biNgat) {
            cout << "File: " << tenTep << " (n = " << n
                 << ") -> Bo qua (chay qua gioi han " << GIOI_HAN_MS << " ms)\n\n";
            continue;
        }

        string moTaThem = "(so hoan vi: " + to_string(kq.ketQua.giaTriThem) + ")";
        ThongKe::inKetQua(tenTep, n, kq, moTaThem);
        DocTep::ghiDongCSV(tepCSV, "Vet-Can", DocTep::loaiTep(i), tenTep, n, kq);
    }

    tepCSV.close();
    if (soTepDocDuoc == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/vet_can.csv\n";
    return 0;
}
