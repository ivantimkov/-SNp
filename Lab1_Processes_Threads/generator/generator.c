/*
    File: generator.c
    Purpose: Create or rewrite data.dat with random numbers.
    Author: Іван Тімков
*/

#include <windows.h>
#include <stdio.h>
#include <time.h>

int main() {
    HANDLE hFile = CreateFileW(L"data.dat",
        GENERIC_WRITE | GENERIC_READ,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL);


    if (hFile == INVALID_HANDLE_VALUE) {
        printf("Cannot create data.dat\n");
        return 1;
    }

    srand(time(NULL));

    int count = 25;
    int arr[25];

    for (int i = 0; i < count; i++)
        arr[i] = 10 + rand() % 90;

    DWORD written;
    WriteFile(hFile, arr, sizeof(arr), &written, NULL);

    CloseHandle(hFile);

    printf("File data.dat generated successfully.\n");
    return 0;
}
// End of file
