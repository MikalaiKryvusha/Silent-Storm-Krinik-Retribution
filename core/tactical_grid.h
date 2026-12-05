#pragma once

#include <cstdint>
#include <optional>

namespace kr {

struct GridCell {
  std::int32_t column;
  std::int32_t row;

  bool operator==(const GridCell&) const = default;
};

// Rectangular map coordinates. Each row occupies consecutive indices from left to right.
// Nonpositive dimensions describe an empty rectangle. [NOT-TESTED]
class TacticalGrid {
 public:
  TacticalGrid(std::int32_t columns, std::int32_t rows) : columns_(columns), rows_(rows) {}

  [[nodiscard]] bool contains(GridCell cell) const;
  [[nodiscard]] std::optional<std::uint64_t> indexOf(GridCell cell) const;
  [[nodiscard]] std::optional<GridCell> cellAt(std::uint64_t index) const;

 private:
  std::int32_t columns_;
  std::int32_t rows_;
};

}  // namespace kr
