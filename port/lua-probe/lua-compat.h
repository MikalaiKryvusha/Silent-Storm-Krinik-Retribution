// Keep the Lua VM's platform preamble and trace sink within the standalone probe.
// [TESTED: 2026-12-06 · parser diagnostics in Win32 and Chromium · testcases/reports/2026-12-06_port_wasm.md]
#pragma once

#include <cstdarg>
#include "FileIO/StdAfx.h"
#include "FileIO/BasicChunk1.h"

inline void OutputDebugString(const char*) {} // Ignore developer lifecycle traces in this CLI.

inline void DebugTrace(const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    std::vfprintf(stderr, format, arguments);
    va_end(arguments);
}
