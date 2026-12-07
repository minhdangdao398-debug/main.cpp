#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <ctime>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "msimg32.lib")
#pragma comment(lib, "user32.lib")

volatile bool g_running = true;
volatile int g_stage = 0;

// Ham tao man hinh xanh co dien Windows 7 bi nhieu loan mo dau
void RunFakeBSOD() {
    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);
    HDC hdc = GetDC(NULL);

    HBRUSH blueBrush = CreateSolidBrush(RGB(0, 0, 170));
    RECT rect = { 0, 0, w, h };

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));

    HFONT hFontWin7 = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Lucida Console");
    SelectObject(hdc, hFontWin7);

    const char* bsodLines[] = {
        "A problem has been detected and Windows has been shut down to prevent damage",
        "to your computer.",
        "",
        "CRITICAL_OBJECT_TERMINATION",
        "",
        "If this is the first time you've seen this Stop error screen,",
        "restart your computer. If this screen appears again, follow",
        "these steps:",
        "",
        "Check to make sure any new hardware or software is properly installed.",
        "If this is a new installation, ask your hardware or software manufacturer",
        "for any Windows updates you might need.",
        "",
        "If problems continue, disable or remove any newly installed hardware",
        "or software. Disable BIOS memory options such as caching or shadowing.",
        "If you need to use Safe Mode to remove or disable components, restart",
        "your computer, press F8 to select Advanced Startup Options, and then",
        "select Safe Mode.",
        "",
        "Technical information:",
        "",
        "*** STOP: 0x000000F4 (0x00000003, 0x89A12B40, 0x89A12CB4, 0x805D2970)",
        "",
        "***  sulfoxide.sys - Address F86B5A89 base at F86B5000, DateStamp 62a1b4c0",
        "",
        "Collecting data for crash dump ...",
        "Initializing disk for crash dump ...",
        "Beginning dump of physical memory.",
        "Dumping physical memory to disk: 100"
    };
    int lineCount = sizeof(bsodLines) / sizeof(bsodLines[0]);

    for (int i = 0; i < 45 && g_running; i++) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            g_running = false;
            break;
        }

        FillRect(hdc, &rect, blueBrush);
        for (int line = 0; line < lineCount; line++) {
            TextOutA(hdc, 35, 35 + line * 24, bsodLines[line], lstrlenA(bsodLines[line]));
        }

        for (int g = 0; g < 14; g++) {
            int gy = rand() % h;
            int gh = 4 + (rand() % 30);
            int shift = (rand() % 81) - 40;
            BitBlt(hdc, shift, gy, w, gh, hdc, 0, gy, SRCCOPY);
        }

        if (i % 5 == 0) {
            HBRUSH redTint = CreateSolidBrush(RGB(255, 40, 40));
            SelectObject(hdc, redTint);
            PatBlt(hdc, 0, 0, w, h, PATINVERT);
            DeleteObject(redTint);
        }
        Sleep(80);
    }

    DeleteObject(hFontWin7);
    DeleteObject(blueBrush);
    ReleaseDC(NULL, hdc);
    InvalidateRect(NULL, NULL, TRUE);
}

// Am thanh Bytebeat bien thien qua 8 giai doan
DWORD WINAPI AudioThread(LPVOID lpParam) {
    const int sampleRate = 8000;
    const int totalSeconds = 48; // 8 giai doan x 6 giay
    const int bufferSize = sampleRate * totalSeconds;
    BYTE* buffer = new BYTE[bufferSize];

    for (DWORD t = 0; t < (DWORD)bufferSize; t++) {
        int sec = t / sampleRate;
        if (sec < 6) {
            buffer[t] = (BYTE)((t * ((t >> 12 | t >> 8) & 63 & t >> 4)));
        } else if (sec < 12) {
            buffer[t] = (BYTE)((t * (t >> 5 | t >> 8)) >> (t >> 16));
        } else if (sec < 18) {
            buffer[t] = (BYTE)(((t >> 6 | t | t >> (t >> 16)) * 10 + ((t >> 11) & 7)));
        } else if (sec < 24) {
            buffer[t] = (BYTE)((t >> 7 | t | t >> 6) * 10 + 4 * (t & t >> 13 | t >> 6));
        } else if (sec < 30) {
            buffer[t] = (BYTE)((t * ((t >> 9 | t >> 13) & 15)) & 129);
        } else if (sec < 36) {
            buffer[t] = (BYTE)((t * (t >> 8 | t >> 9) & 46 & t >> 8) ^ (t & t >> 13 | t >> 6));
        } else if (sec < 42) {
            buffer[t] = (BYTE)(((t * 5 & t >> 7) | (t * 3 & t >> 10)) ^ (t >> 4));
        } else {
            buffer[t] = (BYTE)((t * ((t >> 3 | t >> 9) & 82 & t >> 9)));
        }
    }

    WAVEFORMATEX wfx = { WAVE_FORMAT_PCM, 1, sampleRate, sampleRate, 1, 8, 0 };
    HWAVEOUT hWaveOut;
    if (waveOutOpen(&hWaveOut, WAVE_MAPPER, &wfx, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) {
        WAVEHDR header = { (LPSTR)buffer, (DWORD)bufferSize, 0, 0, 0, 0, 0, 0 };
        waveOutPrepareHeader(hWaveOut, &header, sizeof(WAVEHDR));
        waveOutWrite(hWaveOut, &header, sizeof(WAVEHDR));

        while (g_running && !(header.dwFlags & WHDR_DONE)) {
            Sleep(100);
        }
        waveOutReset(hWaveOut);
        waveOutUnprepareHeader(hWaveOut, &header, sizeof(WAVEHDR));
        waveOutClose(hWaveOut);
    }

    delete[] buffer;
    return 0;
}

// Chuoi hieu ung GDI + Pixel Shaders ket hop
DWORD WINAPI VisualThread(LPVOID lpParam) {
    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);
    HDC hdc = GetDC(NULL);
    HDC hdcMem = CreateCompatibleDC(hdc);

    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    RGBQUAD* pixels = NULL;
    HBITMAP hbm = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void**)&pixels, NULL, 0);
    SelectObject(hdcMem, hbm);

    double angle = 0.0;
    int frame = 0;

    while (g_running) {
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            g_running = false;
            break;
        }

        if (g_stage == 0) {
            // Stage 1: Rung lac + Dao mau (Invert Shake)
            BitBlt(hdc, (rand() % 25) - 12, (rand() % 25) - 12, w, h, hdc, 0, 0, NOTSRCCOPY);
            Sleep(35);
        }
        else if (g_stage == 1) {
            // Stage 2: Pixel Shader XOR Plasma + Song mau
            BitBlt(hdcMem, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
            for (int y = 0; y < h; y += 2) {
                for (int x = 0; x < w; x += 2) {
                    int idx = y * w + x;
                    BYTE xorVal = (BYTE)((x ^ y) + frame * 8);
                    pixels[idx].rgbRed ^= xorVal;
                    pixels[idx].rgbGreen ^= (xorVal >> 1);
                    pixels[idx].rgbBlue ^= (xorVal << 1);
                }
            }
            BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);
            Sleep(15);
        }
        else if (g_stage == 2) {
            // Stage 3: Song Sin ngang + doc bien dang man hinh
            BitBlt(hdcMem, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
            for (int y = 0; y < h; y += 4) {
                int offset = (int)(sin(angle + y * 0.035) * 30.0);
                BitBlt(hdc, offset, y, w, 4, hdcMem, 0, y, SRCCOPY);
            }
            angle += 0.4;
            Sleep(15);
        }
        else if (g_stage == 3) {
            // Stage 4: Hieu ung thu phong huong tam (Radial Zoom Tunnel) + Mau HSL
            HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
            SelectObject(hdc, brush);
            StretchBlt(hdc, 20, 20, w - 40, h - 40, hdc, 0, 0, w, h, PATINVERT);
            DeleteObject(brush);
            Sleep(25);
        }
        else if (g_stage == 4) {
            // Stage 5: Pixel Shader Dich chuyen kenh mau RGB (Chromatic Aberration)
            BitBlt(hdcMem, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
            int shift = 12;
            for (int y = 0; y < h; y++) {
                for (int x = shift; x < w - shift; x++) {
                    int idx = y * w + x;
                    pixels[idx].rgbRed = pixels[idx - shift].rgbRed;
                    pixels[idx].rgbBlue = pixels[idx + shift].rgbBlue;
                }
            }
            BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);
            Sleep(20);
        }
        else if (g_stage == 5) {
            // Stage 6: Hinh hoc GDI (Vong tron & Da giac chong lop)
            HPEN pen = CreatePen(PS_SOLID, 3, RGB(rand() % 256, rand() % 256, rand() % 256));
            HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
            SelectObject(hdc, pen);
            SelectObject(hdc, brush);
            int cx = rand() % w, cy = rand() % h, r = 50 + rand() % 200;
            Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
            BitBlt(hdc, (rand() % 11) - 5, (rand() % 11) - 5, w, h, hdc, 0, 0, SRCINVERT);
            DeleteObject(pen);
            DeleteObject(brush);
            Sleep(20);
        }
        else if (g_stage == 6) {
            // Stage 7: Pixel Shader Song cau vong (Rainbow Sine Shader)
            BitBlt(hdcMem, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
            for (int y = 0; y < h; y++) {
                BYTE rWave = (BYTE)(127 + 127 * sin(y * 0.02 + angle));
                BYTE gWave = (BYTE)(127 + 127 * sin(y * 0.02 + angle + 2.0));
                BYTE bWave = (BYTE)(127 + 127 * sin(y * 0.02 + angle + 4.0));
                for (int x = 0; x < w; x += 2) {
                    int idx = y * w + x;
                    pixels[idx].rgbRed = (pixels[idx].rgbRed + rWave) / 2;
                    pixels[idx].rgbGreen = (pixels[idx].rgbGreen + gWave) / 2;
                    pixels[idx].rgbBlue = (pixels[idx].rgbBlue + bWave) / 2;
                }
            }
            BitBlt(hdc, 0, 0, w, h, hdcMem, 0, 0, SRCCOPY);
            angle += 0.25;
            Sleep(15);
        }
            else {
            // Stage 8: Cao trao cuoi (Tong hop nhieu hat + Xoay + Nhay cuong do cao)
            HBRUSH brush = CreateSolidBrush(RGB(rand() % 256, rand() % 256, rand() % 256));
            SelectObject(hdc, brush);
            PatBlt(hdc, rand() % w, rand() % h, rand() % 500, rand() % 500, PATINVERT);
            StretchBlt(hdc, -15, -15, w + 30, h + 30, hdc, 0, 0, w, h, SRCINVERT);
            DeleteObject(brush);
            Sleep(15);
        }
        frame++;
    }

    DeleteObject(hbm);
    DeleteDC(hdcMem);
    ReleaseDC(NULL, hdc);
    InvalidateRect(NULL, NULL, TRUE);
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    srand((unsigned int)time(NULL));

    int msg = MessageBoxA(
        NULL,
        "Sulfoxide-Safe (Extended Shaders & GDI Edition)\n"
        "- Fake Windows 7 Glitch BSOD + 8 giai doan Shaders/GDI & Bytebeat.\n"
        "- An toan 100%: Khong pha o cung, khong ghi de MBR.\n"
        "- Nhan phim ESC bat cu luc nao de thoat ngay.\n\n"
        "Canh bao anh sang nhap nhay cuong do cao! Ban co muon chay khong?",
        "Sulfoxide-Safe",
        MB_YESNO | MB_ICONWARNING
    );

    if (msg != IDYES) return 0;

    RunFakeBSOD();
    if (!g_running) return 0;

    HANDLE hAudio = CreateThread(NULL, 0, AudioThread, NULL, 0, NULL);
    HANDLE hVisual = CreateThread(NULL, 0, VisualThread, NULL, 0, NULL);

    // Chay lan luot 8 giai doan (moi giai doan 6 giay = 48 giay)
    for (int s = 0; s < 8 && g_running; s++) {
        g_stage = s;
        for (int i = 0; i < 60 && g_running; i++) {
            Sleep(100);
        }
    }

    g_running = false;
    WaitForSingleObject(hVisual, 1000);
    WaitForSingleObject(hAudio, 1000);
    InvalidateRect(NULL, NULL, TRUE);

    return 0;
}

