#include "tactical_pathfinding.h"

#include <algorithm>
#include <array>
#include <deque>

namespace kr {
namespace {

constexpr std::array kNeighbors{GridCell{1, 0}, GridCell{-1, 0}, GridCell{0, 1}, GridCell{0, -1}};

bool isBlocked(std::span<const GridCell> blocked, GridCell cell) {
  return std::find(blocked.begin(), blocked.end(), cell) != blocked.end();
}

}  // namespace

MovementRange::MovementRange(const TacticalGrid& grid, TacticalUnit unit, std::span<const GridCell> blocked)
    : grid_(grid) {
  const auto origin = grid_.indexOf(unit.cell);
  if (!origin || isBlocked(blocked, unit.cell)) return;

  std::deque<GridCell> frontier{unit.cell};
  visited_.emplace(*origin, Visit{unit.cell, 0});

  // FIFO traversal and fixed neighbor order keep equal-cost path choices deterministic.
  while (!frontier.empty()) {
    const auto current = frontier.front();
    frontier.pop_front();
    const unsigned cost = visit(current)->cost;
    if (cost == unit.actionPoints) continue;

    for (const GridCell offset : kNeighbors) {
      const GridCell next{current.column + offset.column, current.row + offset.row};
      const auto address = grid_.indexOf(next);
      if (!address || isBlocked(blocked, next)) continue;
      if (visited_.try_emplace(*address, Visit{current, cost + 1}).second) frontier.push_back(next);
    }
  }
}

const MovementRange::Visit* MovementRange::visit(GridCell cell) const {
  const auto address = grid_.indexOf(cell);
  if (!address) return nullptr;
  const auto found = visited_.find(*address);
  return found == visited_.end() ? nullptr : &found->second;
}

std::optional<unsigned> MovementRange::costTo(GridCell destination) const {
  const auto* entry = visit(destination);
  if (!entry) return std::nullopt;
  return entry->cost;
}

std::vector<GridCell> MovementRange::pathTo(GridCell destination) const {
  std::vector<GridCell> path;
  const auto* entry = visit(destination);
  while (entry && entry->cost != 0) {
    path.push_back(destination);
    destination = entry->previous;
    entry = visit(destination);
  }
  std::reverse(path.begin(), path.end());
  return path;
}

bool tryRoute(const TacticalGrid& grid, TacticalUnit& unit, std::span<const GridCell> route,
              std::span<const GridCell> blocked) {
  if (route.empty() || route.size() > unit.actionPoints || isBlocked(blocked, unit.cell)) return false;

  TacticalUnit result = unit;
  for (const GridCell cell : route) {
    if (isBlocked(blocked, cell) || !tryStep(grid, result, cell)) return false;
  }
  unit = result;
  return true;
}

}  // namespace kr
