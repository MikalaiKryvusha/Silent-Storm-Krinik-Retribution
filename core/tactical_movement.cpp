#include "tactical_movement.h"

#include <cstdlib>

namespace kr {

bool canStep(const TacticalGrid& grid, const TacticalUnit& unit, GridCell destination) {
  if (unit.actionPoints == 0 || !grid.contains(unit.cell) || !grid.contains(destination)) return false;

  const auto dx = std::int64_t{destination.column} - unit.cell.column;
  const auto dy = std::int64_t{destination.row} - unit.cell.row;
  return std::abs(dx) + std::abs(dy) == 1;
}

bool tryStep(const TacticalGrid& grid, TacticalUnit& unit, GridCell destination) {
  if (!canStep(grid, unit, destination)) return false;

  unit.cell = destination;
  --unit.actionPoints;
  return true;
}

}  // namespace kr
