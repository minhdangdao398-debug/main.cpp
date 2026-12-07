#include <windows.h>
#include <cmath>
#include <ctime>
#include <thread>
#include <atomic>

// Thời gian chạy: 7 phút = 420.000 mili-giây
const DWORD DURATION_MS = 420000;
std::atomic<bool> g_Running(true);
DWORD g_StartTime = 0;

// 1. Luồng phát âm thanh Bytebeat (Nâng tần số 16000Hz ở phút 1 cho đúng nhạc Khối tam giác & lập phương)
void AudioThread() {
    const int sampleRate = 16000; // Tần số 16kHz giúp tiếng nhạc khối 3D thanh và chuẩn tốc độ
    const int bufferSize = 16000; // 1 giây mỗi buffer
    WAVEFORMATEX wfx = { WAVE_FORMAT_PCM, 1, sampleRate, sampleRate, 1, 8, 0 };
    HWAVEOUT hWaveOut;
    if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
        return;
    }

    char* buffer1 = new char[bufferSize];
    char* buffer2 = new char[bufferSize];
    WAVEHDR hdr1 = { buffer1, bufferSize, 0, 0, 0, 0, 0, 0 };
    WAVEHDR hdr2 = { buffer2, bufferSize, 0, 0, 0, 0, 0, 0 };

    waveOutPrepareHeader(hWaveOut, &hdr1, sizeof(WAVEHDR));
    waveOutPrepareHeader(hWaveOut, &hdr2, sizeof(WAVEHDR));

    DWORD t = 0;
    int currentBuf = 0;

    while (g_Running) {
        DWORD elapsed = GetTickCount() - g_StartTime;
        int stage = (elapsed / 60000) % 7;

        WAVEHDR* activeHdr = (currentBuf == 0) ? &hdr1 : &hdr2;
        char* buf = activeHdr->lpData;

        for (int i = 0; i < bufferSize; ++i, ++t) {
            BYTE sample = 0;
            // Chia đôi biến thời gian ở các phút sau để giữ đúng tông trầm 8kHz
            DWORD t8 = t / 2;
            switch (stage) {
                case 0: // Phút 1: Nhạc cảnh Khối tam giác & lập phương 3D (chuẩn 16kHz)
                    sample = (t * ((t & 4096 ? (t % 65536 < 59392 ? 7 : t & 4) : 16) ^ (1 & t >> 14))) >> (3 & -t >> (t & 2048 ? 2 : 10));
                    break;
                case 1: // Phút 2: Nhịp bass điện tử kết hợp tiếng gõ nhịp
                    sample = ((t8 >> 4) * (13 & (0x8898a989 >> (t8 >> 11 & 30)))) | (t8 >> 4);
                    break;
                case 2: // Phút 3: Âm thanh sóng vuông biến thiên (Dubstep Bytebeat)
                    sample = ((t8 * (42 & t8 >> 10)) ^ (t8 >> 4)) + (t8 >> 5);
                    break;
                case 3: // Phút 4: Giai điệu huyền bí kiểu hộp nhạc bị lỗi
                    sample = ((t8 * ((t8 >> 12 | t8 >> 8) & 63 & t8 >> 4)) ^ (t8 >> 5)) & 240;
                    break;
                case 4: // Phút 5: Nhịp trống dồn dập kết hợp tiếng synth cao
                    sample = ((t8 * 5 & t8 >> 7) | (t8 * 3 & t8 >> 10)) ^ (t8 >> 6);
                    break;
                case 5: // Phút 6: Âm trầm sâu rền vang (Deep Bass Glitch)
                    sample = ((t8 >> 6 | t8 | t8 >> (t8 >> 16)) * 12) ^ (t8 >> 7);
                    break;
                case 6: // Phút 7 (Cao trào): Hòa âm tốc độ cao bùng nổ kết thúc
                    sample = ((t8 * (t8 >> 5 | t8 >> 8)) >> (t8 >> 16)) | (t8 * (t8 >> 9 & t8 >> 11));
                    break;
            }
            buf[i] = static_cast<char>(sample);
        }

        waveOutWrite(hWaveOut, activeHdr, sizeof(WAVEHDR));
        currentBuf = 1 - currentBuf;

        while (g_Running && !(activeHdr->dwFlags & WHDR_DONE)) {
            Sleep(10);
        }
    }

    waveOutReset(hWaveOut);
    waveOutUnprepareHeader(hWaveOut, &hdr1, sizeof(WAVEHDR));
    waveOutUnprepareHeader(hWaveOut, &hdr2, sizeof(WAVEHDR));
    waveOutClose(hWaveOut);
    delete[] buffer1;
    delete[] buffer2;
}

// Hàm vẽ cả Khối lập phương 3D và Khối chóp tam giác 3D xoay lồng nhau
void Draw3DShapes(HDC hdc, int cx, int cy, double size, double angleX, double angleY) {
    // 1. Khối lập phương (8 đỉnh, 12 cạnh)
    double cubeV[8][3] = {
        {-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
        {-1, -1,  1}, {1, -1,  1}, {1, 1,  1}, {-1, 1,  1}
    };
    int cubeE[12][2] = {
        {0,1}, {1,2}, {2,3}, {3,0},
        {4,5}, {5,6}, {6,7}, {7,4},
        {0,4}, {1,5}, {2,6}, {3,7}
    };

    POINT projC[8];
    for (int i = 0; i < 8; ++i) {
        double x = cubeV[i][0], y = cubeV[i][1], z = cubeV[i][2];
        double x1 = x * cos(angleY) - z * sin(angleY);
        double z1 = x * sin(angleY) + z * cos(angleY);
        double y2 = y * cos(angleX) - z1 * sin(angleX);
        double z2 = y * sin(angleX) + z1 * cos(angleX);
        double fov = 3.5 / (z2 + 4.0);
        projC[i].x = cx + static_cast<int>(x1 * size * fov);
        projC[i].y = cy + static_cast<int>(y2 * size * fov);
    }

    // 2. Khối chóp tam giác (Tứ diện đều: 4 đỉnh, 6 cạnh)
    double pyrV[4][3] = {
        {0, -1.3, 0}, {-1.1, 0.9, -0.8}, {1.1, 0.9, -0.8}, {0, 0.9, 1.1}
    };
    int pyrE[6][2] = {
        {0,1}, {0,2}, {0,3}, {1,2}, {2,3}, {3,1}
    };

    POINT projP[4];
    for (int i = 0; i < 4; ++i) {
        double x = pyrV[i][0], y = pyrV[i][1], z = pyrV[i][2];
        double x1 = x * cos(-angleY * 1.5) - z * sin(-angleY * 1.5);
        double z1 = x * sin(-angleY * 1.5) + z * cos(-angleY * 1.5);
        double y2 = y * cos(angleX * 1.2) - z1 * sin(angleX * 1.2);
        double z2 = y * sin(angleX * 1.2) + z1 * cos(angleX * 1.2);
        double fov = 3.5 / (z2 + 4.0);
        projP[i].x = cx + static_cast<int>(x1 * (size * 0.75) * fov);
        projP[i].y = cy + static_cast<int>(y2 * (size * 0.75) * fov);
    }

    HPEN penCube = CreatePen(PS_SOLID, 5, RGB(rand() % 256, rand() % 256, rand() % 256));
    HPEN oldPen = (HPEN)SelectObject(hdc, penCube);
    for (int i = 0; i < 12; ++i) {
        MoveToEx(hdc, projC[cubeE[i][0]].x, projC[cubeE[i][0]].y, NULL);
        LineTo(hdc, projC[cubeE[i][1]].x, projC[cubeE[i][1]].y);
    }

    HPEN penPyr = CreatePen(PS_SOLID, 5, RGB(rand() % 256, rand() % 256, rand() % 256));
    SelectObject(hdc, penPyr);
    for (int i = 0; i < 6; ++i) {
        MoveToEx(hdc, projP[pyrE[i][0]].x, projP[pyrE[i][0]].y, NULL);
        LineTo(hdc, projP[pyrE[i][1]].x, projP[pyrE[i][1]].y);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(penCube);
    DeleteObject(penPyr);
}

// 2. Luồng hiệu ứng đồ họa GDI trên màn hình
void GDIThread() {
    srand(static_cast<unsigned>(time(NULL)));
    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);
    HDC hdc = GetDC(NULL);

    HICON icons[] = {
        LoadIcon(NULL, IDI_ERROR),
        LoadIcon(NULL, IDI_WARNING),
        LoadIcon(NULL, IDI_INFORMATION),
        LoadIcon(NULL, IDI_QUESTION)
    };

    double angle = 0.0;
    const wchar_t* channelName = L"\u0110\u0103nggLover10063";

    while (g_Running) {
        DWORD elapsed = GetTickCount() - g_StartTime;
        if (elapsed >= DURATION_MS) {
            g_Running = false;
            break;
        }

        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            g_Running = false;
            break;
        }

        int stage = (elapsed / 60000) % 7;

        switch (stage) {
            case 0: {
                // Phút 1: Khối tam giác & khối lập phương 3D xoay rực rỡ giữa màn hình
                Draw3DShapes(hdc, w / 2, h / 2, 360.0, angle, angle * 1.3);
                BitBlt(hdc, (rand() % 7) - 3, (rand() % 7) - 3, w, h, hdc, 0, 0, SRCCOPY);
                angle += 0.1;
                Sleep(25);
                break;
            }
            case 1: {
                // Phút 2: Sóng uốn lượn ngang màn hình
                for (int y = 0; y < h; y += 16) {
                    int offset = static_cast<int>(25.0 * sin(y / 25.0 + angle));
                    BitBlt(hdc, offset, y, w, 16, hdc, 0, y, SRCCOPY);
                }
                angle += 0.3;
                Sleep(20);
                break;
            }
            case 2: {
                // Phút 3: Phủ màu RGB ngẫu nhiên + Rung lắc màn hình
                HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
                SelectObject(hdc, brush);
                PatBlt(hdc, 0, 0, w, h, PATINVERT);
                DeleteObject(brush);
                BitBlt(hdc, (rand() % 11) - 5, (rand() % 11) - 5, w, h, hdc, 0, 0, SRCCOPY);
                Sleep(50);
                break;
            }
            case 3: {
                // Phút 4: Icon Windows bay xoắn ốc + Nhân bản con trỏ chuột
                int cx = w / 2 + static_cast<int>(cos(angle) * (w / 3));
                int cy = h / 2 + static_cast<int>(sin(angle * 1.5) * (h / 3));
                DrawIcon(hdc, cx, cy, icons[rand() % 4]);

                POINT cursor;
                GetCursorPos(&cursor);
                DrawIcon(hdc, cursor.x + (rand() % 40 - 20), cursor.y + (rand() % 40 - 20), icons[0]);

                BitBlt(hdc, rand() % w, rand() % h, 200, 200, hdc, rand() % w, rand() % h, NOTSRCCOPY);
                angle += 0.15;
                Sleep(15);
                break;
            }
            case 4: {
                // Phút 5: Hiệu ứng tan chảy màn hình (Screen Melt)
                int x = rand() % w;
                int sliceWidth = (rand() % 60) + 20;
                int drop = (rand() % 20) + 5;
                BitBlt(hdc, x, drop, sliceWidth, h, hdc, x, 0, SRCCOPY);
                Sleep(5);
                break;
            }
            case 5: {
                // Phút 6: Bẻ cong không gian màn hình (PlgBlt)
                POINT pts[3];
                int shift = static_cast<int>(30.0 * sin(angle));
                pts[0] = { shift, 0 };
                pts[1] = { w + shift, shift };
                pts[2] = { 0, h - shift };
                PlgBlt(hdc, pts, hdc, 0, 0, w, h, NULL, 0, 0);
                angle += 0.2;
                Sleep(30);
                break;
            }
            case 6: {
                // Phút 7: Cao trào kết hợp đa hiệu ứng & tên kênh ĐănggLover10063
                HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
                SelectObject(hdc, brush);
                PatBlt(hdc, 0, 0, w, h, PATINVERT);
                DeleteObject(brush);

