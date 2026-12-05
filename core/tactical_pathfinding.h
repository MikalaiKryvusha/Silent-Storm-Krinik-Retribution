#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

#include "tactical_movement.h"

namespace kr {

// Shortest four-way routes from one unit position within its current AP. [NOT-TESTED]
class MovementRange {
 public:
  MovementRange(const TacticalGrid& grid, TacticalUnit unit, std::span<const GridCell> blocked);

  [[nodiscard]] std::optional<unsigned> costTo(GridCell destination) const;
  [[nodiscard]] std::vector<GridCell> pathTo(GridCell destination) const;

 private:
  struct Visit {
    GridCell previous;
    unsigned cost;
  };

  [[nodiscard]] const Visit* visit(GridCell cell) const;

  TacticalGrid grid_;
  std::unordered_map<std::uint64_t, Visit> visited_;
};

// The path excludes the source. Commit position and AP only after all steps pass current rules.
[[nodiscard]] bool tryRoute(const TacticalGrid& grid, TacticalUnit& unit, std::span<const GridCell> route,
                            std::span<const GridCell> blocked);

}  // namespace kr
