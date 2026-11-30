#include "pch.h"
#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <TlHelp32.h>
#include <sstream>
#include <charconv>
#include <future>
#include <atomic>
#include <thread>

DWORD GetProcessIDbyName(const std::wstring& name) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    DWORD pid = 0;

    if (Process32FirstW(snapshot, &pe)) {
        while (Process32NextW(snapshot, &pe)) {
            if (name == pe.szExeFile) {
                pid = pe.th32ProcessID;
                break;
            }
        }
    }
    CloseHandle(snapshot);
    return pid;
}

uintptr_t GetModuleBaseAddress(DWORD pid, const std::wstring& moduleName) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    uintptr_t base = 0;

    if (Module32FirstW(snapshot, &me)) {
        do {
            if (moduleName == me.szModule) {
                base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
                break;
            }
        } while (Module32NextW(snapshot, &me));
    }
    CloseHandle(snapshot);
    return base;
}

void checkMemory(int value, DWORD pid, uintptr_t base) {
    HANDLE hProc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION,
        FALSE, pid);
    if (!hProc) {
        std::cerr << "OpenProcess failed: " << GetLastError() << std::endl;
    }

    int v = 0;
    SIZE_T bytesRead = 0;
    ReadProcessMemory(hProc, (LPCVOID)(base + 0x10), &v, sizeof(v), &bytesRead);

    SIZE_T bytesWritten = 0;
    //WriteProcessMemory(hProc, (LPVOID)(base + 0x10), &value, sizeof(value), &bytesWritten);

    CloseHandle(hProc);
}

std::vector<uintptr_t> FindValue(HANDLE hProc, int targetValue) {
    std::vector<uintptr_t> results;

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    uintptr_t addr = (uintptr_t)si.lpMinimumApplicationAddress;
    uintptr_t maxAddr = (uintptr_t)si.lpMaximumApplicationAddress;

    MEMORY_BASIC_INFORMATION mbi;

    while (addr < maxAddr) {
        if (VirtualQueryEx(hProc, (LPCVOID)addr, &mbi, sizeof(mbi)) == 0)
            break;

        bool readable = (mbi.State == MEM_COMMIT) &&
            (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE |
                PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) &&
            !(mbi.Protect & PAGE_GUARD) &&
            !(mbi.Protect & PAGE_NOACCESS);

        if (readable) {
            std::vector<uint8_t> buffer(mbi.RegionSize);
            SIZE_T bytesRead = 0;

            if (ReadProcessMemory(hProc, mbi.BaseAddress,
                buffer.data(), mbi.RegionSize, &bytesRead)) {
                for (size_t i = 0; i + sizeof(int) <= bytesRead; i += 1) {
                    int val = reinterpret_cast<int>(&buffer[i]);
                    if (val == targetValue) {
                        results.push_back((uintptr_t)mbi.BaseAddress + i);
                    }
                }
            }
        }
        addr += mbi.RegionSize;
    }
    return results;
}

std::vector<uintptr_t> FilterByValue(HANDLE hProc,const std::vector<uintptr_t>& candidates,int expectedValue) {
    std::vector<uintptr_t> filtered;
    for (auto addr : candidates) {
        int val = 0;
        SIZE_T read = 0;
        if (ReadProcessMemory(hProc, (LPCVOID)addr, &val, sizeof(val), &read)
            && read == sizeof(val) && val == expectedValue) {
            filtered.push_back(addr);
        }
    }
    return filtered;
}

inline bool FloatEquals(float a, float b, float eps = 0.001f) {
    return std::fabs(a - b) <= eps;
}

std::vector<uintptr_t> FindFloatFast(HANDLE hProc, float target, float eps = 0.001f) {
    std::vector<uintptr_t> results;
    SYSTEM_INFO si; GetSystemInfo(&si);

    uintptr_t addr = (uintptr_t)si.lpMinimumApplicationAddress;
    uintptr_t maxAddr = (uintptr_t)si.lpMaximumApplicationAddress;
    MEMORY_BASIC_INFORMATION mbi;

    while (addr < maxAddr) {
        if (!VirtualQueryEx(hProc, (LPCVOID)addr, &mbi, sizeof(mbi))) break;
        bool scan = (mbi.State == MEM_COMMIT) &&
            (mbi.Type == MEM_PRIVATE) &&
            (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE)) &&
            !(mbi.Protect & PAGE_GUARD);

        if (scan) {
            std::vector<uint8_t> buf(mbi.RegionSize);
            SIZE_T n = 0;
            if (ReadProcessMemory(hProc, mbi.BaseAddress, buf.data(), mbi.RegionSize, &n)) {
                for (size_t i = 0; i + 4 <= n; i += 4) { 
                    float v; std::memcpy(&v, &buf[i], 4);
                    if (std::fabs(v - target) <= eps)
                        results.push_back((uintptr_t)mbi.BaseAddress + i);
                }
            }
        }
        addr += mbi.RegionSize;
    }
    return results;
}

std::vector<uintptr_t> FilterByFloat(HANDLE hProc,const std::vector<uintptr_t>& candidates,float expected, float eps = 0.001f) {
    std::vector<uintptr_t> filtered;
    filtered.reserve(candidates.size());
    for (auto a : candidates) {
        float v;
        SIZE_T r = 0;
        if (ReadProcessMemory(hProc, (LPCVOID)a, &v, sizeof(v), &r)
            && r == sizeof(v) && FloatEquals(v, expected, eps)) {
            filtered.push_back(a);
        }
    }
    return filtered;
}

int stage = 1;
float uvalue;
float NewValue;
std::vector<uintptr_t> candidates;

uintptr_t adress;

DWORD pid = GetProcessIDbyName(L"Muck.exe");
uintptr_t base = GetModuleBaseAddress(pid, L"Muck.exe");
HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, pid);

void calibration() {
    if (pid == 0) return;
    if (uvalue != NULL) {
        switch (stage) {
        case 1:
            candidates = FindFloatFast(h, uvalue, 0.1);
            if (candidates.size() < 3 && candidates.size() != 0) {
                adress = candidates[0];
            }
            stage = 2;
            return;
        case 2:
            candidates = FilterByFloat(h, candidates, uvalue, 0.1);
            if (candidates.size() < 3 && candidates.size() != 0) {
                adress = candidates[0];
            }
            stage = 3;
            return;
        case 3:
            candidates = FilterByFloat(h, candidates, uvalue, 0.1);
            if (candidates.size() < 3 && candidates.size() != 0) {
                adress = candidates[0];
            }
            stage = 1;
            return;
        }
    }
    return;
}

int checkCandidates() {
    return candidates.size();
}

uintptr_t obj_adress;
int u_maxhp = 100;
int u_maxshield = 0;

void changeMemory(std::string obj) {
    if (obj == "hp") {
        obj_adress = adress;
    }
    else if (obj == "max_hp") {
        obj_adress = adress + 4;
        u_maxhp = NewValue;
    }
    else if (obj == "shield") {
        obj_adress = adress + 12;
    }
    else if (obj == "max_shield") {
        obj_adress = adress + 16;
        u_maxshield = NewValue;
    }
    else if (obj == "stamina") {
        obj_adress = adress + 20;
    }
    else if (obj == "hungry") {
        obj_adress = adress + 28;
    }
    else if (obj == "money") {
        obj_adress = adress + 0x1853DB464;
    }
    else {
        return;
    }

    if (obj_adress != NULL) {
        if (obj == "money" || obj == "max_hp" || obj == "shield" || obj == "max_shield") {
            int NewValueInt = NewValue;
            WriteProcessMemory(h, (LPVOID)obj_adress, &NewValueInt, sizeof(NewValueInt), nullptr);
        }
        else {
            WriteProcessMemory(h, (LPVOID)obj_adress, &NewValue, sizeof(NewValue), nullptr);
        }
    }
}

static std::atomic<bool> controlvalues{ false };

void controlmaxhp() {
    if (controlvalues.exchange(true)) return;
    std::thread([] {
        while (controlvalues.load()) {
            int MaxHpInt = u_maxhp;
            int MaxShieldInt = u_maxshield;
            uintptr_t hpadress = adress + 4;
            uintptr_t shieldadress = adress + 16;
            WriteProcessMemory(h, (LPVOID)hpadress, &MaxHpInt, sizeof(MaxHpInt), nullptr);
            WriteProcessMemory(h, (LPVOID)shieldadress, &MaxShieldInt, sizeof(MaxShieldInt), nullptr);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
    }).detach();
}

void stopcontrolmaxhp() {
    controlvalues.store(false);
}

//FFFF 81D9 C369 B670
//FFFF 8156 7934 B590