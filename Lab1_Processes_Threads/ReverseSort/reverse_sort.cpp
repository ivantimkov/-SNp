#include <windows.h>
#include <iostream>
#include <thread>
#include <chrono>

#define ARRAY_SIZE 25

int wmain() {
    std::wcout << L"Press SPACE to start reverse sorting...\n";

    while (!(GetAsyncKeyState(VK_SPACE) & 0x8000)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    HANDLE hFile = CreateFileW(L"data.dat", GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (hFile == INVALID_HANDLE_VALUE) { std::wcerr << L"Error opening file.\n"; return 1; }

    HANDLE hMap = CreateFileMappingW(hFile, NULL, PAGE_READWRITE, 0, 0, L"SharedFileMap");
    if (!hMap) { std::wcerr << L"Error creating mapping.\n"; CloseHandle(hFile); return 1; }

    int* base = (int*)MapViewOfFile(hMap, FILE_MAP_ALL_ACCESS, 0, 0, 0);
    if (!base) { std::wcerr << L"Error mapping view.\n"; CloseHandle(hMap); CloseHandle(hFile); return 1; }

    int* arr = base;
    int* flags = base + ARRAY_SIZE;

    HANDLE hMutex = CreateMutexW(NULL, FALSE, L"Global\\DataMutex");
    if (!hMutex) { std::wcerr << L"Error creating mutex.\n"; UnmapViewOfFile(base); CloseHandle(hMap); CloseHandle(hFile); return 1; }

    // Selection sort descending
    for (int i = 0; i < ARRAY_SIZE - 1; i++) {
        int max_idx = i;
        for (int j = i + 1; j < ARRAY_SIZE; j++) {
            WaitForSingleObject(hMutex, INFINITE);
            __try { if (arr[j] > arr[max_idx]) max_idx = j; }
            __finally { ReleaseMutex(hMutex); }
        }

        if (max_idx != i) {
            WaitForSingleObject(hMutex, INFINITE);
            __try { std::swap(arr[i], arr[max_idx]); flags[i] = 2; flags[max_idx] = 2; }
            __finally { ReleaseMutex(hMutex); }
        }

        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    std::wcout << L"Reverse sorting complete.\n";

    UnmapViewOfFile(base);
    CloseHandle(hMutex);
    CloseHandle(hMap);
    CloseHandle(hFile);
    return 0;
}
