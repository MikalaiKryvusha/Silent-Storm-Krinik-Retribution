#pragma once

#include "tactical_grid.h"

namespace kr {

// Position and spendable action points for one prototype unit.
// [TESTED: 2026-12-06 · native movement and headed WebGPU C9 · testcases/reports/2026-12-06_tactical_movement.md]
struct TacticalUnit {
  GridCell cell;
  unsigned actionPoints;
};

[[nodiscard]] bool canStep(const TacticalGrid& grid, const TacticalUnit& unit, GridCell destination);
[[nodiscard]] bool tryStep(const TacticalGrid& grid, TacticalUnit& unit, GridCell destination);

}  // namespace kr
