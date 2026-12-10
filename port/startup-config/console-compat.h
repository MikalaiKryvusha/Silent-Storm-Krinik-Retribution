// Platform declarations for the pinned command registry.
// [TESTED: 2026-12-10 · direct and nested engine startup configs in Chromium · testcases/reports/2026-12-10_browser_startup_config.md]
#pragma once

#include "compat.h"

#include <cmath>
#include <cstdarg>
#include <cwchar>
#include <iostream>
#include <limits>

using WCHAR = wchar_t;
using std::endl;

namespace NStr {
std::string ToAscii(const std::wstring& text);
}

inline std::ostream& operator<<(std::ostream& out, const std::wstring& text) {
  return out << NStr::ToAscii(text);
}

#define csSystem std::clog
#define CC_RED ""
#define CC_BLUE ""

inline int Float2Int(float value) {
  const double rounded = std::nearbyint(static_cast<double>(value));
  if (!(rounded >= std::numeric_limits<int>::min() && rounded <= std::numeric_limits<int>::max())) {
    return std::numeric_limits<int>::min();
  }
  return static_cast<int>(rounded);
}
