
#include <windows.h>
#include <mmsystem.h>
#include <math.h>
#include <stdlib.h>

// Thời gian chạy tổng: 5 phút = 300,000 mili-giây
const DWORD RUN_TIME_MS = 5 * 60 * 1000;
bool isRunning = true;

struct Vec3 {
    double x, y, z;
};

// ==========================================================
// LUỒNG 1: ÂM THANH BYTEBEAT CHUẨN PHONG CÁCH SOLARIS (5 PHÚT)
// ==========================================================
DWORD WINAPI SolarisBytebeat(LPVOID lpParam) {
    HWAVEOUT hWaveOut = 0;
    // Chuẩn 8-bit PCM, Mono, 8000Hz
    WAVEFORMATEX wfx = { WAVE_FORMAT_PCM, 1, 8000, 8000, 1, 8, 0 };
    waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL);

    const DWORD totalSamples = 8000 * 300; // 5 phút
    char* buffer = new char[totalSamples];

    for (DWORD t = 0; t < totalSamples; t++) {
        if (t < 480000) {
            // Giai đoạn 1: Giai điệu Bytebeat réo rắt đặc trưng của Solaris
            buffer[t] = (char)((t * ((t >> 12 | t >> 8) & 63 & t >> 4)));
        } 
        else if (t < 960000) {
            // Giai đoạn 2: Tiếng xung trầm kết hợp tần số cao (Rất giống cảnh ngũ giác)
            buffer[t] = (char)((t * (t >> 8 | t >> 9) & 46 & t >> 8) ^ (t & t >> 13 | t >> 6));
        } 
        else if (t < 1440000) {
            // Giai đoạn 3: Nhịp điện tử dồn dập (Sierpinski / Glitch beat)
            buffer[t] = (char)((t & t >> 8) * (t >> 11 | t >> 13));
        } 
        else if (t < 1920000) {
            // Giai đoạn 4: Sóng vuông chói tai (Solaris climax synth)
            buffer[t] = (char)(t * ((t >> 9 | t >> 13) & 15) & 129);
        } 
        else {
            // Giai đoạn 5: Biến tấu kết thúc dồn dập
            buffer[t] = (char)((t >> 6 | t | t >> (t >> 16)) * 10 + ((t >> 11) & 7));
        }
    }

    WAVEHDR header = { buffer, totalSamples, 0, 0, 0, 0, 0, 0 };
    waveOutPrepareHeader(hWaveOut, &header, sizeof(WAVEHDR));
    waveOutWrite(hWaveOut, &header, sizeof(WAVEHDR));

    DWORD start = GetTickCount();
    while (isRunning && (GetTickCount() - start < RUN_TIME_MS)) {
        Sleep(100);
    }

    waveOutReset(hWaveOut);
    waveOutUnprepareHeader(hWaveOut, &header, sizeof(WAVEHDR));
    waveOutClose(hWaveOut);
    delete[] buffer;
    return 0;
}

// ==========================================================
// HIỆU ỨNG ĐẶC TRƯNG TRONG ẢNH: ĐA GIÁC ĐỒNG TÂM ĐẢO MÀU
// ==========================================================
void DrawConcentricPolygons(HDC hdc, int cx, int cy, int sides, double baseRadius, double rotation) {
    // Đảo màu từng lớp đa giác từ ngoài vào trong để tạo các viền sọc trắng-đen/âm bản như ảnh
    SetROP2(hdc, R2_NOT); // Chế độ vẽ đảo ngược màu nền màn hình

    for (int ring = 6; ring >= 1; ring--) {
        double r = baseRadius * (ring / 6.0);
        POINT pts[10];
        for (int i = 0; i < sides; i++) {
            double theta = rotation + (2.0 * 3.14159265 * i / sides);
            pts[i].x = cx + (int)(cos(theta) * r);
            pts[i].y = cy + (int)(sin(theta) * r);
        }

        HBRUSH nullBrush = (HBRUSH)GetStockObject(NULL_BRUSH);
        HPEN thickPen = CreatePen(PS_SOLID, (int)(baseRadius / 14.0), RGB(255, 255, 255));
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, nullBrush);
        HPEN oldPen = (HPEN)SelectObject(hdc, thickPen);

        Polygon(hdc, pts, sides);

        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(thickPen);
    }

    SetROP2(hdc, R2_COPYPEN); // Trả lại chế độ vẽ bình thường
}

// ==========================================================
// HÀM VẼ KHỐI LẬP PHƯƠNG 3D XOAY
// ==========================================================
void Draw3DCube(HDC hdc, int cx, int cy, double size, double angleX, double angleY, double angleZ) {
    Vec3 vertices[8] = {
        {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
        {-1, -1,  1}, {1, -1,  1}, {1, 1,  1}, {-1, 1,  1}
    };
    int edges[12][2] = {
        {0,1}, {1,2}, {2,3}, {3,0},
        {4,5}, {5,6}, {6,7}, {7,4},
        {0,4}, {1,5}, {2,6}, {3,7}
    };

    POINT proj[8];
    for (int i = 0; i < 8; i++) {
        double x = vertices[i].x, y = vertices[i].y, z = vertices[i].z;
        double y1 = y * cos(angleX) - z * sin(angleX);
        double z1 = y * sin(angleX) + z * cos(angleX);
        y = y1; z = z1;

        double x2 = x * cos(angleY) + z * sin(angleY);
        double z2 = -x * sin(angleY) + z * cos(angleY);
        x = x2; z = z2;

        double x3 = x * cos(angleZ) - y * sin(angleZ);
        double y3 = x * sin(angleZ) + y * cos(angleZ);
        x = x3; y = y3;

        double factor = 4.0 / (4.0 + z);
        proj[i].x = cx + (int)(x * size * factor);
        proj[i].y = cy + (int)(y * size * factor);
    }

    SetROP2(hdc, R2_NOT);
    HPEN pen = CreatePen(PS_SOLID, 5, RGB(255, 255, 255));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    for (int i = 0; i < 12; i++) {
        MoveToEx(hdc, proj[edges[i][0]].x, proj[edges[i][0]].y, NULL);
        LineTo(hdc, proj[edges[i][1]].x, proj[edges[i][1]].y);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(pen);
    SetROP2(hdc, R2_COPYPEN);
}

// ==========================================================
// HÀM VẼ TAM GIÁC ĐẢO MÀU
// ==========================================================
void DrawInvertTriangles(HDC hdc, int w, int h) {
    SetROP2(hdc, R2_NOT);
    POINT pts[3];
    for (int i = 0; i < 3; i++) {
        pts[i].x = rand() % w;
        pts[i].y = rand() % h;
    }
    HBRUSH brush = CreateSolidBrush(RGB(255, 255, 255));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    Polygon(hdc, pts, 3);
    SelectObject(hdc, oldBrush);
    DeleteObject(brush);
    SetROP2(hdc, R2_COPYPEN);
}

// ==========================================================
// HÀM CHÍNH CHẠY 6 PHÂN CẢNH GDI TRONG 5 PHÚT
// ==========================================================
int main() {
    int msg = MessageBoxA(
        NULL,
        "Day la HP-safe.exe (Mo phong chuan hieu ung Solaris GDI: Da giac long nhau dao mau, Khoi 3D, Tam giac & Bytebeat 5 phut - Hoan toan an toan).\n\nNhan giu phim ESC bat cu luc nao de dung ngay.\nBan muon bat dau?",
        "HP-safe.exe",
        MB_YESNO | MB_ICONWARNING
    );

    if (msg != IDYES) return 0;

    ShowWindow(GetConsoleWindow(), SW_HIDE);

    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);
    HDC hdc = GetDC(NULL);

    HANDLE hAudio = CreateThread(NULL, 0, SolarisBytebeat, NULL, 0, NULL);

    DWORD startTime = GetTickCount();
    double phase = 0.0;
    double angle = 0.0;
    int p1X = w / 3, p1Y = h / 2, vx1 = 14, vy1 = 11;
    int p2X = (w * 2) / 3, p2Y = h / 3, vx2 = -12, vy2 = 15;

    while (GetTickCount() - startTime < RUN_TIME_MS) {
        DWORD elapsed = GetTickCount() - startTime;

        // CẢNH 1 (0 - 50s): Hiệu ứng các vòng ngũ giác/đa giác lồng nhau đảo màu y hệt ảnh của bạn
        if (elapsed < 50000) {
            InvalidateRect(NULL, NULL, TRUE); // Xóa khung cũ để đa giác di chuyển mượt
            Sleep(15);
            DrawConcentricPolygons(hdc, p1X, p1Y, 5, 260, angle);
            DrawConcentricPolygons(hdc, p2X, p2Y, 6, 220, -angle * 1.2);

            p1X += vx1; p1Y += vy1;
            if (p1X < 150 || p1X > w - 150) vx1 = -vx1;
            if (p1Y < 150 || p1Y > h - 150) vy1 = -vy1;

            p2X += vx2; p2Y += vy2;
            if (p2X < 150 || p2X > w - 150) vx2 = -vx2;
            if (p2Y < 150 || p2Y > h - 150) vy2 = -vy2;

            angle += 0.07;
            Sleep(25);
        }
        // CẢNH 2 (50s - 100s): Khối lập phương 3D xoay + Tam giác đảo màu
        else if (elapsed < 100000) {
            Draw3DCube(hdc, p1X, p1Y, 160, angle, angle * 1.2, angle * 0.8);
            DrawInvertTriangles(hdc, w, h);
            p1X += vx1; p1Y += vy1;
            if (p1X < 120 || p1X > w - 120) vx1 = -vx1;
            if (p1Y < 120 || p1Y > h - 120) vy1 = -vy1;
            angle += 0.09;
            Sleep(30);
        }
        // CẢNH 3 (100s - 150s): Vỡ hạt & Làm tối màn hình (Solaris Pixelate)
        else if (elapsed < 150000) {
            StretchBlt(hdc, 0, 0, w / 3, h / 3, hdc, 0, 0, w, h, SRCCOPY);
            StretchBlt(hdc, 0, 0, w, h, hdc, 0, 0, w / 3, h / 3, SRCCOPY);
            HBRUSH dark = CreateSolidBrush(RGB(12, 12, 18));
            SelectObject(hdc, dark);
            PatBlt(hdc, 0, 0, w, h, PATINVERT);
            DeleteObject(dark);
            Sleep(45);
        }
        // CẢNH 4 (150s - 200s): Sóng Sin uốn lượn toàn màn hình
        else if (elapsed < 200000) {
            for (int y = 0; y < h; y += 5) {
                int offset = (int)(sin(phase + y * 0.03) * 25);
                BitBlt(hdc, offset, y, w, 5, hdc, 0, y, SRCCOPY);
            }
            phase += 0.35;
            Sleep(15);
        }
        // CẢNH 5 (200s - 250s): Các khối vuông nhiễu loạn (Glitch Squares)
        else if (elapsed < 250000) {
            for (int i = 0; i < 6; i++) {
                int size = (rand() % 280) + 40;
                int x1 = rand() % w;
                int y1 = rand() % h;
                BitBlt(hdc, x1, y1, size, size, hdc, x1 + (rand() % 40 - 20), y1 + (rand() % 40 - 20), SRCINVERT);
            }
            Sleep(20);
        }
        // CẢNH 6 (250s - 300s): Cao trào tổng hợp (Đa giác đồng tâm + 3D Cube + Đường hầm chớp màu)
        else {
            StretchBlt(hdc, 15, 15, w - 30, h - 30, hdc, 0, 0, w, h, SRCCOPY);
            DrawConcentricPolygons(hdc, w / 2, h / 2, 5, 300, angle);
            Draw3DCube(hdc, w / 2, h / 2, 150, angle, -angle, angle);
            
            HBRUSH flash = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
            SelectObject(hdc, flash);
            PatBlt(hdc, 0, 0, w, h, PATINVERT);
            DeleteObject(flash);

            angle += 0.12;
            Sleep(30);
        }

        // Nhấn giữ phím ESC để thoát ngay lập tức
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
