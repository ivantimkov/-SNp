#include <windows.h>
#include <iostream>

#define ID_TIMER 1
#define ARRAY_SIZE 25

int* arr = nullptr;
int* flags = nullptr; // масив прапорів
HANDLE hMutex = nullptr;
HANDLE hMap = nullptr;
HANDLE hFile = nullptr;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_TIMER:
        InvalidateRect(hwnd, NULL, TRUE);
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        if (arr && flags && hMutex) {
            WaitForSingleObject(hMutex, INFINITE);
            __try {
                int y = 20;
                for (int i = 0; i < ARRAY_SIZE; i++) {
                    // вибір кольору за програмою
                    if (flags[i] == 1) SetTextColor(hdc, RGB(255, 0, 0)); // sorter
                    else if (flags[i] == 2) SetTextColor(hdc, RGB(0, 0, 255)); // reverse_sorter
                    else SetTextColor(hdc, RGB(0, 0, 0));

                    wchar_t line[200];
                    swprintf_s(line, sizeof(line) / sizeof(wchar_t), L"%2d: ", arr[i]);
                    TextOutW(hdc, 10, y, line, wcslen(line));
                    for (int j = 0; j < arr[i]; j++) TextOutW(hdc, 60 + j * 5, y, L"*", 1);

                    flags[i] = 0; // обнулення прапору після малювання
                    y += 20;
                }
            }
            __finally { ReleaseMutex(hMutex); }
        }

        EndPaint(hwnd, &ps);
        break;
    }

    case WM_DESTROY:
        if (arr) UnmapViewOfFile(arr);
        if (hMap) CloseHandle(hMap);
        if (hFile) CloseHandle(hFile);
        if (hMutex) CloseHandle(hMutex);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE prev, PWSTR cmd, int show) {
    hFile = CreateFileW(L"data.dat", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE) { MessageBoxW(NULL, L"Cannot open data.dat", L"Error", MB_OK | MB_ICONERROR); return 1; }

    hMap = CreateFileMappingW(hFile, NULL, PAGE_READWRITE, 0, 0, L"SharedFileMap");
    if (!hMap) { MessageBoxW(NULL, L"Cannot create file mapping", L"Error", MB_OK | MB_ICONERROR); CloseHandle(hFile); return 1; }

    int* base = (int*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!base) { MessageBoxW(NULL, L"Cannot map view", L"Error", MB_OK | MB_ICONERROR); CloseHandle(hMap); CloseHandle(hFile); return 1; }

    arr = base;
    flags = base + ARRAY_SIZE; // прапори

    hMutex = CreateMutexW(NULL, FALSE, L"Global\\DataMutex");
    if (!hMutex) { MessageBoxW(NULL, L"Cannot create mutex", L"Error", MB_OK | MB_ICONERROR); UnmapViewOfFile(base); CloseHandle(hMap); CloseHandle(hFile); return 1; }

    WNDCLASSW wc = { 0 };
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hInstance = hInst;
    wc.lpszClassName = L"ViewerClass";
    wc.lpfnWndProc = WndProc;
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"ViewerClass", L"Shared Memory Viewer",
        WS_OVERLAPPEDWINDOW, 100, 100, 700, 600, NULL, NULL, hInst, NULL);

    ShowWindow(hwnd, show);
    SetTimer(hwnd, ID_TIMER, 500, NULL);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }

    return 0;
}
