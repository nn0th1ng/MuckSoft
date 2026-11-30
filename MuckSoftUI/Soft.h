#pragma once
#include <pch.h>
#include <windows.h>
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <TlHelp32.h>
#include <sstream>
#include <charconv>

extern float uvalue;
extern float NewValue;
extern int stage;
extern DWORD pid;
extern uintptr_t obj_adress;
extern uintptr_t adress;
extern std::vector<uintptr_t> candidates;

std::vector<uintptr_t> FilterByFloat(HANDLE, const std::vector<uintptr_t>&, float, float);
std::vector<uintptr_t> FindFloatFast(HANDLE, float, float);
DWORD GetProcessIDbyName(const std::wstring&);
void changeMemory(std::string);
void controlmaxhp();
void stopcontrolmaxhp();

int checkCandidates();
void calibration();