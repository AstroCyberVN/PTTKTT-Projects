/*
 * ============================================================================
 * DE 2: BAI TOAN NGUOI BAN HANG (TSP) - NHANH CAN (BRANCH AND BOUND)
 * ============================================================================
 * Y tuong: de quy nhu Vet Can, nhung tinh them mot "can duoi" de loai bo
 * (cat tia) nhanh truoc khi duyet tiep neu chi phi da lon hon ket qua tot nhat.
 * Can duoi = chi phi dang co + tong canh nho nhat cua cac thanh pho con lai.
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
    long long giaTriThem; // cot "them" trong CSV: so nhanh bi cat tia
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

// Giai bai toan TSP bang Nhanh Can (Branch and Bound)
class NhanhCan {
public:
    NhanhCan(const MaTran& duLieu, int gioiHan)
        : maTran(duLieu), soThanhPho(duLieu.soThanhPho),
          daDiQua(duLieu.soThanhPho, false),
          canhNhoNhat(duLieu.soThanhPho, VO_CUC),
          chiPhiTotNhat(VO_CUC), soPhepToan(0), soNhanhCatTia(0),
          gioiHanMs(gioiHan), soLanKiemTra(0), quaThoiGian(false) {
        hanhTrinh.push_back(0); // xuat phat tu thanh pho 0
        daDiQua[0] = true;
    }

    KetQua giai() {
        batDau = chrono::high_resolution_clock::now();
        long long tongCanhNhoNhat = tinhCanhNhoNhat();
        if (tongCanhNhoNhat >= VO_CUC) return taoKetQua();

        timHanhTrinh(0, 1, 0, tongCanhNhoNhat);
        return taoKetQua();
    }

private:
    const MaTran& maTran;
    int soThanhPho;
    vector<bool> daDiQua;
    vector<int> hanhTrinh;
    vector<int> hanhTrinhTotNhat;
    vector<long long> canhNhoNhat; // canh nho nhat di ra cua moi thanh pho
    long long chiPhiTotNhat;
    long long soPhepToan;
    long long soNhanhCatTia;
    double gioiHanMs;
    chrono::high_resolution_clock::time_point batDau;
    long long soLanKiemTra;
    bool quaThoiGian;

    KetQua taoKetQua() {
        KetQua kq;
        kq.chiPhiNhoNhat = chiPhiTotNhat;
        kq.hanhTrinh = hanhTrinhTotNhat;
        kq.soPhepToan = soPhepToan;
        kq.giaTriThem = soNhanhCatTia;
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

    // Tim canh re nhat di ra tung thanh pho va tong cua chung (can duoi ban dau)
    long long tinhCanhNhoNhat() {
        long long tong = 0;
        for (int i = 0; i < soThanhPho; i++) {
            for (int j = 0; j < soThanhPho; j++) {
                soPhepToan++;
                if (i != j && maTran.chiPhi[i][j] < canhNhoNhat[i])
                    canhNhoNhat[i] = maTran.chiPhi[i][j];
            }
            if (canhNhoNhat[i] >= VO_CUC) return VO_CUC;
            tong += canhNhoNhat[i];
        }
        return tong;
    }

    // De quy Nhanh Can
    // chiPhiHienTai: tong chi phi cua duong dang di
    // canDuoiConLai: tong canh nho nhat cua nhung thanh pho chua di
    void timHanhTrinh(int thanhPhoHienTai, int soDinhDaDi,
                      long long chiPhiHienTai, long long canDuoiConLai) {
        if (hetGio()) return; // bi ngat vi chay qua gioi han

        if (soDinhDaDi == soThanhPho) {
            soPhepToan++;
            if (maTran.chiPhi[thanhPhoHienTai][0] < VO_CUC) {
                long long tong = chiPhiHienTai + maTran.chiPhi[thanhPhoHienTai][0];
                if (tong < chiPhiTotNhat) {
                    chiPhiTotNhat = tong;
                    hanhTrinhTotNhat = hanhTrinh;
                    hanhTrinhTotNhat.push_back(0); // khep kin ve thanh pho 0
                }
            }
            return;
        }

        // Gom cac thanh pho ke tiep roi sap xep theo chi phi tang dan
        vector<pair<long long, int>> danhSachKe;
        for (int den = 0; den < soThanhPho; den++) {
            soPhepToan++;
            if (!daDiQua[den] && maTran.chiPhi[thanhPhoHienTai][den] < VO_CUC)
                danhSachKe.push_back(pair<long long, int>(maTran.chiPhi[thanhPhoHienTai][den], den));
        }
        sort(danhSachKe.begin(), danhSachKe.end());

        // Can duoi con lai sau khi bo canh nho nhat cua thanh pho hien tai
        long long canDuoiMoi = canDuoiConLai - canhNhoNhat[thanhPhoHienTai];

        for (int i = 0; i < (int)danhSachKe.size(); i++) {
            long long trongSo = danhSachKe[i].first;
            int den = danhSachKe[i].second;

            soPhepToan++; // dem phep tinh va so sanh can duoi
            long long chiPhiMoi = chiPhiHienTai + trongSo;
            long long canDuoi = chiPhiMoi + canDuoiMoi;

            // Cat tia neu can duoi >= ket qua tot nhat hien tai
            if (canDuoi >= chiPhiTotNhat) {
                soNhanhCatTia++;
                continue;
            }

            daDiQua[den] = true;
            hanhTrinh.push_back(den);

            timHanhTrinh(den, soDinhDaDi + 1, chiPhiMoi, canDuoiMoi);

            hanhTrinh.pop_back();
            daDiQua[den] = false;
            if (quaThoiGian) return;
        }
    }
};

// Do thoi gian, tinh thong ke va in ket qua
class ThongKe {
public:
    // Chay Nhanh Can nhieu lan va do thoi gian moi lan
    static KetQuaDo doNhieuLan(const MaTran& maTran, int soLan = SO_LAN_CHAY) {
        KetQuaDo kq;
        kq.biNgat = false;
        for (int lan = 0; lan < soLan; lan++) {
            auto batDau = chrono::high_resolution_clock::now();
            NhanhCan baiGiai(maTran, GIOI_HAN_MS);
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
    if (!DocTep::moTepCSV("results/nhanh_can.csv", tepCSV)) return 1;

    cout << "=== NHANH CAN (BRANCH AND BOUND) - LAP 5 LAN ===\n\n";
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
        string moTaThem = "(so nhanh cat tia: " + to_string(kq.ketQua.giaTriThem) + ")";
        ThongKe::inKetQua(tenTep, n, kq, moTaThem);
        DocTep::ghiDongCSV(tepCSV, "Nhanh-Can", DocTep::loaiTep(i), tenTep, n, kq);
    }

    tepCSV.close();
    if (soTepDocDuoc == 0) {
        cout << "Khong tim thay file test nao trong 'tests/'. Hay chay genTest.exe truoc!\n";
        return 1;
    }
    cout << "Da luu so lieu tho vao results/nhanh_can.csv\n";
    return 0;
}
