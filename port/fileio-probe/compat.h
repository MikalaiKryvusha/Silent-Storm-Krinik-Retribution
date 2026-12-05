// Standard declarations required by the staged FileIO translation units.
// [TESTED: 2026-12-06 · staged Win32 build and four archive cases · testcases/reports/2026-12-06_port_fileio.md]
#pragma once

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <list>
#include <new>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <vector>

using namespace std; // The pinned source expects the upstream preamble's using-directive.
using DWORD = std::uint32_t;
static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4, "FileIO index uses 32-bit fields");

#define ASSERT(expression) assert(expression)
#define dbgnew new
#define externA5 extern

#include "Misc/Basic2.h"
