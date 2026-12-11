/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Test selection of a substituted keyboard layout
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>
#include <windows.h>
#include "kbswitch.h"

static const WCHAR substitute[] = L"d0010409";
static const WCHAR usName[] = L"00000409";
static const WCHAR ukName[] = L"00000809";
static const WCHAR windowClass[] = L"LiberNTKeyboardSwitcherTest";

static HKL requestedLayout;
static UINT requestCount;

static LRESULT CALLBACK TestWindow(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INPUTLANGCHANGEREQUEST)
    {
        requestedLayout = (HKL)lparam;
        ++requestCount;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

static HWND FindSwitcher(HANDLE process)
{
    ULONGLONG until = GetTickCount64() + 5000;
    do
    {
        HWND window = FindWindowW(INDICATOR_CLASSW, NULL);
        if (window)
            return window;
        if (!process || WaitForSingleObject(process, 25) != WAIT_TIMEOUT)
            break;
    } while (GetTickCount64() < until);
    return NULL;
}

static HWND StartSwitcher(PROCESS_INFORMATION *process)
{
    HWND window = FindSwitcher(NULL);
    if (window)
        return window;

    WCHAR path[MAX_PATH];
    WCHAR *name;
    DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return NULL;
    name = wcsrchr(path, L'\\');
    if (!name)
        return NULL;
    ++name;
    if (FAILED(StringCchCopyW(name, ARRAYSIZE(path) - (name - path), L"kbswitch.exe")))
        return NULL;

    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
    {
        length = GetSystemDirectoryW(path, ARRAYSIZE(path));
        if (!length || length >= ARRAYSIZE(path) ||
            FAILED(StringCchCatW(path, ARRAYSIZE(path), L"\\kbswitch.exe")))
            return NULL;
    }

    STARTUPINFOW startup = { sizeof(startup) };
    if (!CreateProcessW(path, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, process))
        return NULL;
    window = FindSwitcher(process->hProcess);
    if (window)
    {
        DWORD owner;
        if (!GetWindowThreadProcessId(window, &owner) || owner != process->dwProcessId)
            window = NULL;
    }
    return window;
}

static void CheckActiveLayout(HKL layout, LPCWSTR name, WCHAR expected)
{
    ok(GetKeyboardLayout(0) == layout, "Active HKL %p for %ls, expected %p\n",
       GetKeyboardLayout(0), name, layout);

    WCHAR activeName[KL_NAMELENGTH] = { 0 };
    ok(GetKeyboardLayoutNameW(activeName), "GetKeyboardLayoutNameW failed: %lu\n", GetLastError());
    ok(!lstrcmpiW(activeName, name), "Active layout is %ls, expected %ls\n", activeName, name);

    BYTE keys[256] = { 0 };
    WCHAR text[2] = { 0 };
    keys[VK_SHIFT] = 0x80;
    UINT scan = MapVirtualKeyW('2', MAPVK_VK_TO_VSC);
    INT count = ToUnicode('2', scan, keys, text, ARRAYSIZE(text), 0);
    ok(count == 1 && text[0] == expected, "Shift+2 produced %d chars, first U+%04x, expected U+%04x\n",
       count, text[0], expected);
}

static void CheckSelection(HWND switcher, UINT index, HKL layout, LPCWSTR name, WCHAR expected)
{
    DWORD_PTR result;
    requestedLayout = NULL;
    requestCount = 0;
    BOOL sent = SendMessageTimeoutW(switcher, WM_COMMAND, ID_LANG_BASE + index, 0,
                                    SMTO_ABORTIFHUNG | SMTO_BLOCK, 5000, &result);
    ok(sent, "Could not select layout %ls, error %lu\n", name, GetLastError());
    if (!sent)
        return;

    ULONGLONG until = GetTickCount64() + 3000;
    do
    {
        MSG message;
        while (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE))
            DispatchMessageW(&message);
        if (requestCount)
            break;
        MsgWaitForMultipleObjects(0, NULL, FALSE, 25, QS_ALLINPUT);
    } while (GetTickCount64() < until);

    ok(requestCount != 0, "No layout request for %ls\n", name);
    ok(requestedLayout == layout, "Requested %p for %ls, expected %p\n", requestedLayout, name, layout);
    CheckActiveLayout(layout, name, expected);
}

START_TEST(SubstitutedLayout)
{
    WNDCLASSW cls = { 0 };
    HWND window = NULL, switcher = NULL;
    HKL original = GetKeyboardLayout(0), us = NULL, uk = NULL;
    HKL layouts[64], previouslyLoaded[64];
    int previousCount = GetKeyboardLayoutList(ARRAYSIZE(previouslyLoaded), previouslyLoaded);
    HKEY key = NULL;
    BOOL installedSubstitute = FALSE;
    PROCESS_INFORMATION process = { 0 };
    DWORD_PTR result;

    cls.lpfnWndProc = TestWindow;
    cls.hInstance = GetModuleHandleW(NULL);
    cls.lpszClassName = windowClass;
    if (!RegisterClassW(&cls))
    {
        skip("Cannot register a test window, error %lu\n", GetLastError());
        return;
    }
    window = CreateWindowW(windowClass, L"Keyboard layout test", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, 320, 100, NULL, NULL, cls.hInstance, NULL);
    if (!window || !SetForegroundWindow(window) || GetFocus() != window)
    {
        skip("An interactive desktop with keyboard focus is required\n");
        goto cleanup;
    }

    LONG error = RegCreateKeyExW(HKEY_CURRENT_USER, L"Keyboard Layout\\Substitutes", 0, NULL, 0,
                                 KEY_QUERY_VALUE | KEY_SET_VALUE, NULL, &key, NULL);
    ok(error == ERROR_SUCCESS, "Cannot open the layout substitution key: %ld\n", error);
    if (error != ERROR_SUCCESS)
        goto cleanup;
    error = RegQueryValueExW(key, substitute, NULL, NULL, NULL, NULL);
    if (error != ERROR_FILE_NOT_FOUND)
    {
        skip("The layout substitution %ls is already in use or unavailable (%ld)\n", substitute, error);
        goto cleanup;
    }
    error = RegSetValueExW(key, substitute, 0, REG_SZ, (const BYTE *)ukName, sizeof(ukName));
    ok(error == ERROR_SUCCESS, "Cannot set the layout substitution: %ld\n", error);
    if (error != ERROR_SUCCESS)
        goto cleanup;
    installedSubstitute = TRUE;

    us = LoadKeyboardLayoutW(usName, KLF_NOTELLSHELL | KLF_ACTIVATE);
    uk = LoadKeyboardLayoutW(substitute, KLF_SUBSTITUTE_OK | KLF_NOTELLSHELL);
    if (!us || !uk)
    {
        skip("US and UK layouts could not be loaded, handles %p and %p\n", us, uk);
        goto cleanup;
    }
    ok(us != uk && LOWORD(us) == LOWORD(uk), "Expected two layouts under one language, got %p and %p\n", us, uk);
    if (us == uk || LOWORD(us) != LOWORD(uk))
        goto cleanup;

    ActivateKeyboardLayout(uk, 0);
    CheckActiveLayout(uk, ukName, L'"');
    ActivateKeyboardLayout(us, 0);
    CheckActiveLayout(us, usName, L'@');

    switcher = StartSwitcher(&process);
    if (!switcher)
    {
        if (process.hProcess)
        {
            DWORD exitCode = 0;
            GetExitCodeProcess(process.hProcess, &exitCode);
            ok(FALSE, "The keyboard switcher window did not appear, process status %#lx\n", exitCode);
        }
        else if (GetLastError() == ERROR_FILE_NOT_FOUND)
        {
            win_skip("The LiberNT keyboard switcher is unavailable\n");
        }
        else
        {
            ok(FALSE, "Could not start the keyboard switcher, error %lu\n", GetLastError());
        }
        goto cleanup;
    }

    int count = GetKeyboardLayoutList(ARRAYSIZE(layouts), layouts);
    int usIndex = -1, ukIndex = -1;
    for (int i = 0; i < count; ++i)
    {
        if (layouts[i] == us)
            usIndex = i;
        if (layouts[i] == uk)
            ukIndex = i;
    }
    ok(usIndex >= 0 && ukIndex >= 0, "The layout list lacks %p or %p\n", us, uk);
    if (usIndex < 0 || ukIndex < 0)
        goto cleanup;

    BOOL sent = SendMessageTimeoutW(switcher, WM_WINDOW_ACTIVATE, (WPARAM)window, 0,
                                    SMTO_ABORTIFHUNG | SMTO_BLOCK, 5000, &result);
    ok(sent, "Could not update the switcher's layout list, error %lu\n", GetLastError());
    if (sent)
    {
        CheckSelection(switcher, ukIndex, uk, ukName, L'"');
        CheckSelection(switcher, usIndex, us, usName, L'@');
    }

cleanup:
    if (process.hProcess)
    {
        if (switcher)
            PostMessageW(switcher, WM_CLOSE, 0, 0);
        if (WaitForSingleObject(process.hProcess, 5000) == WAIT_TIMEOUT)
        {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 1000);
        }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    if (original)
        ActivateKeyboardLayout(original, 0);
    for (int i = 0; i < previousCount; ++i)
    {
        if (previouslyLoaded[i] == us)
            us = NULL;
        if (previouslyLoaded[i] == uk)
            uk = NULL;
    }
    if (uk && uk != us)
        UnloadKeyboardLayout(uk);
    if (us)
        UnloadKeyboardLayout(us);
    if (key)
    {
        if (installedSubstitute)
            RegDeleteValueW(key, substitute);
        RegCloseKey(key);
    }
    if (window)
        DestroyWindow(window);
    UnregisterClassW(windowClass, cls.hInstance);
}
