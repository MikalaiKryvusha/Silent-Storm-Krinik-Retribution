#include "tactical_grid.h"

namespace kr {

bool TacticalGrid::contains(GridCell cell) const {
  return cell.column >= 0 && cell.column < columns_ && cell.row >= 0 && cell.row < rows_;
}

std::optional<std::uint64_t> TacticalGrid::indexOf(GridCell cell) const {
  if (!contains(cell)) return std::nullopt;

  // Widen before multiplication so logical indices match on native and WASM32.
  return static_cast<std::uint64_t>(cell.row) * columns_ + cell.column;
}

std::optional<GridCell> TacticalGrid::cellAt(std::uint64_t index) const {
  if (columns_ <= 0 || rows_ <= 0) return std::nullopt;

  const auto columns = static_cast<std::uint64_t>(columns_);
  const auto row = index / columns;
  if (row >= static_cast<std::uint64_t>(rows_)) return std::nullopt;

  return GridCell{static_cast<std::int32_t>(index % columns), static_cast<std::int32_t>(row)};
}

}  // namespace kr
