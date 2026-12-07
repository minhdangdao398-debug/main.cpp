#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <thread>
#include <atomic>

const DWORD MAX_TIME = 10 * 60 * 1000; // 10 phút
DWORD startTime = 0;
std::atomic<bool> g_Running(true);
std::atomic<int> g_CurrentStage(0);

// 1. Luồng âm thanh Bytebeat (8 giai điệu khác nhau thay đổi đồng bộ theo từng hiệu ứng)
void AudioThread() {
    const int sampleRate = 16000;
    const int bufferSize = 16000;
    WAVEFORMATEX wfx = { WAVE_FORMAT_PCM, 1, sampleRate, sampleRate, 1, 8, 0 };
    HWAVEOUT hWaveOut;
    if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;

    char* buffer1 = new char[bufferSize];
    char* buffer2 = new char[bufferSize];
    WAVEHDR hdr1 = { buffer1, bufferSize, 0, 0, 0, 0, 0, 0 };
    WAVEHDR hdr2 = { buffer2, bufferSize, 0, 0, 0, 0, 0, 0 };

    waveOutPrepareHeader(hWaveOut, &hdr1, sizeof(WAVEHDR));
    waveOutPrepareHeader(hWaveOut, &hdr2, sizeof(WAVEHDR));

    DWORD t = 0;
    int currentBuf = 0;

    while (g_Running) {
        int stage = g_CurrentStage.load();
        WAVEHDR* activeHdr = (currentBuf == 0) ? &hdr1 : &hdr2;
        char* buf = activeHdr->lpData;

        for (int i = 0; i < bufferSize; ++i, ++t) {
            BYTE sample = 0;
            DWORD t8 = t / 2;
            switch (stage) {
                case 0: // Giai điệu Khối tam giác & lập phương 3D Solaris (16kHz)
                    sample = (t * ((t & 4096 ? (t % 65536 < 59392 ? 7 : t & 4) : 16) ^ (1 & t >> 14))) >> (3 & -t >> (t & 2048 ? 2 : 10));
                    break;
                case 1: // Nhịp bass điện tử kết hợp tiếng gõ nhịp
                    sample = ((t8 >> 4) * (13 & (0x8898a989 >> (t8 >> 11 & 30)))) | (t8 >> 4);
                    break;
                case 2: // Sóng vuông Dubstep Bytebeat
                    sample = ((t8 * (42 & t8 >> 10)) ^ (t8 >> 4)) + (t8 >> 5);
                    break;
                case 3: // Giai điệu hộp nhạc huyền bí
                    sample = ((t8 * ((t8 >> 12 | t8 >> 8) & 63 & t8 >> 4)) ^ (t8 >> 5)) & 240;
                    break;
                case 4: // Nhịp trống dồn dập + synth cao
                    sample = ((t8 * 5 & t8 >> 7) | (t8 * 3 & t8 >> 10)) ^ (t8 >> 6);
                    break;
                case 5: // Âm trầm sâu rền vang (Deep Bass Glitch)
                    sample = ((t8 >> 6 | t8 | t8 >> (t8 >> 16)) * 12) ^ (t8 >> 7);
                    break;
                case 6: // Giai điệu Chiptune cổ điển nhịp nhanh
                    sample = (t8 * ((t8 >> 9 | t8 >> 13) & 15)) & 129;
                    break;
                case 7: // Hòa âm tốc độ cao bùng nổ
                    sample = ((t8 * (t8 >> 5 | t8 >> 8)) >> (t8 >> 16)) | (t8 * (t8 >> 9 & t8 >> 11));
                    break;
            }
            buf[i] = static_cast<char>(sample);
        }

        waveOutWrite(hWaveOut, activeHdr, sizeof(WAVEHDR));
        currentBuf = 1 - currentBuf;
        while (g_Running && !(activeHdr->dwFlags & WHDR_DONE)) Sleep(10);
    }

    waveOutReset(hWaveOut);
    waveOutUnprepareHeader(hWaveOut, &hdr1, sizeof(WAVEHDR));
    waveOutUnprepareHeader(hWaveOut, &hdr2, sizeof(WAVEHDR));
    waveOutClose(hWaveOut);
    delete[] buffer1;
    delete[] buffer2;
}

// Hàm vẽ Khối lập phương & Khối chóp tam giác 3D xoay
void Draw3DShapes(HDC dc, int cx, int cy, double size, double angleX, double angleY) {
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
    HPEN oldPen = (HPEN)SelectObject(dc, penCube);
    for (int i = 0; i < 12; ++i) {
        MoveToEx(dc, projC[cubeE[i][0]].x, projC[cubeE[i][0]].y, NULL);
        LineTo(dc, projC[cubeE[i][1]].x, projC[cubeE[i][1]].y);
    }

    HPEN penPyr = CreatePen(PS_SOLID, 5, RGB(rand() % 256, rand() % 256, rand() % 256));
    SelectObject(dc, penPyr);
    for (int i = 0; i < 6; ++i) {
        MoveToEx(dc, projP[pyrE[i][0]].x, projP[pyrE[i][0]].y, NULL);
        LineTo(dc, projP[pyrE[i][1]].x, projP[pyrE[i][1]].y);
    }

    SelectObject(dc, oldPen);
    DeleteObject(penCube);
    DeleteObject(penPyr);
}

// 2. Luồng 8 hiệu ứng GDI toàn màn hình Desktop
void DesktopGDIThread() {
    srand((unsigned int)time(NULL));
    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);
    HDC dc = GetDC(NULL);

    HICON icons[] = {
        LoadIcon(NULL, IDI_ERROR),
        LoadIcon(NULL, IDI_WARNING),
        LoadIcon(NULL, IDI_INFORMATION),
        LoadIcon(NULL, IDI_QUESTION)
    };

    double angle = 0.0;
    const wchar_t* channelName = L"\u0110\u0103nggLover10063";

    while (g_Running) {
        DWORD elapsed = GetTickCount() - startTime;
        if (elapsed >= MAX_TIME) {
            g_Running = false;
            break;
        }

        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            g_Running = false;
            break;
        }

        // Tự động đổi sang hiệu ứng GDI mới sau mỗi 30 giây (30.000 ms)
        int stage = (elapsed / 30000) % 8;
        g_CurrentStage.store(stage);

        switch (stage) {
            case 0: {
                // Hiệu ứng 1 (0s - 30s): Khối tam giác & lập phương 3D xoay rực rỡ + vệt bóng 3D
                Draw3DShapes(dc, w / 2, h / 2, 360.0, angle, angle * 1.3);
                BitBlt(dc, (rand() % 7) - 3, (rand() % 7) - 3, w, h, dc, 0, 0, SRCCOPY);
                angle += 0.1;
                Sleep(25);
                break;
            }
            case 1: {
                // Hiệu ứng 2 (30s - 60s): Đường hầm thu nhỏ vô tận + Đảo màu liên tục
                StretchBlt(dc, 25, 25, w - 50, h - 50, dc, 0, 0, w, h, NOTSRCCOPY);
                Sleep(45);
                break;
            }
            case 2: {
                // Hiệu ứng 3 (60s - 90s): Sóng nước uốn lượn ngang toàn màn hình Desktop
                for (int y = 0; y < h; y += 16) {
                    int offset = static_cast<int>(30.0 * sin(y / 25.0 + angle));
                    BitBlt(dc, offset, y, w, 16, dc, 0, y, SRCCOPY);
                }
                angle += 0.35;
                Sleep(20);
                break;
            }
            case 3: {
                // Hiệu ứng 4 (90s - 120s): Tan chảy màn hình (Screen Melt)
                int x = rand() % w;
                int sliceWidth = (rand() % 70) + 20;
                int drop = (rand() % 25) + 5;
                BitBlt(dc, x, drop, sliceWidth, h, dc, x, 0, SRCCOPY);
                Sleep(5);
                break;
            }
            case 4: {
                // Hiệu ứng 5 (120s - 150s): Bão Icon Windows bay xoắn ốc & bám theo con trỏ chuột
                int cx = w / 2 + static_cast<int>(cos(angle) * (w / 3));
                int cy = h / 2 + static_cast<int>(sin(angle * 1.5) * (h / 3));
                DrawIcon(dc, cx, cy, icons[rand() % 4]);

                POINT cursor;
                GetCursorPos(&cursor);
                DrawIcon(dc, cursor.x + (rand() % 50 - 25), cursor.y + (rand() % 50 - 25), icons[0]);

                BitBlt(dc, rand() % w, rand() % h, 220, 220, dc, rand() % w, rand() % h, NOTSRCCOPY);
                angle += 0.18;
                Sleep(15);
                break;
            }
            case 5: {
                // Hiệu ứng 6 (150s - 180s): Chớp màu RGB ngẫu nhiên + Rung lắc màn hình cực mạnh
                HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
                SelectObject(dc, brush);
                PatBlt(dc, 0, 0, w, h, PATINVERT);
                DeleteObject(brush);
                BitBlt(dc, (rand() % 21) - 10, (rand() % 21) - 10, w, h, dc, 0, 0, SRCCOPY);
                Sleep(45);
                break;
            }
            case 6: {
                // Hiệu ứng 7 (180s - 210s): Bẻ cong không gian màn hình (PlgBlt)
                POINT pts[3];
                int shift = static_cast<int>(35.0 * sin(angle));
                pts[0] = { shift, 0 };
                pts[1] = { w + shift, shift };
                pts[2] = { 0, h - shift };
                PlgBlt(dc, pts, dc, 0, 0, w, h, NULL, 0, 0);
                angle += 0.22;
                Sleep(30);
                break;
            }
                        case 7: {
                HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
                SelectObject(dc, brush);
                PatBlt(dc, 0, 0, w, h, PATINVERT);
                DeleteObject(brush);

                StretchBlt(dc, -20, -20, w + 40, h + 40, dc, 0, 0, w, h, SRCCOPY);
                Draw3DShapes(dc, rand() % w, rand() % h, 240.0, angle, angle);
                SetTextColor(dc, RGB(rand() % 256, rand() % 256, rand() % 256));
                SetBkMode(dc, TRANSPARENT);
                TextOutW(dc, rand() % w, rand() % h, channelName, 15);
                DrawIcon(dc, rand() % w, rand() % h, icons[rand() % 4]);
                angle += 0.15;
                Sleep(35);
                break;
            }
        }
    }

    ReleaseDC(NULL, dc);
    RedrawWindow(NULL, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int msg = MessageBoxW(
        NULL,
        L"Solaris-Safe - \u0110\u0103nggLover10063\n"
        L"- Ch\u1ea1y 8 hi\u1ec7u \u1ee9ng GDI kh\u00e1c nhau tr\u1ef1c ti\u1ebfp tr\u00ean m\u00e0n h\u00ecnh Desktop.\n"
        L"- T\u1ef1 \u0111\u1ed9ng \u0111\u1ed5i hi\u1ec7u \u1ee9ng m\u1ed7i 30 gi\u00e2y (t\u1ed5ng 10 ph\u00fat, an to\u00e0n 100%).\n"
        L"- Nh\u1ea5n ph\u00edm ESC b\u1ea5t c\u1ee9 l\u00fac n\u00e0o \u0111\u1ec3 tho\u00e1t ngay l\u1eadp t\u1ee9c.\n\n"
        L"B\u1ea1n c\u00f3 mu\u1ed1n b\u1eaft \u0111\u1ea7u kh\u00f4ng?",
        L"Solaris-Safe (DanggLover10063)",
        MB_YESNO | MB_ICONINFORMATION
    );

    if (msg != IDYES) return 0;

    startTime = GetTickCount();

    std::thread audio(AudioThread);
    DesktopGDIThread();

    g_Running = false;
    if (audio.joinable()) audio.join();
    return 0;
}
