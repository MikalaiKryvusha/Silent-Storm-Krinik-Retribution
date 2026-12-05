#include <catch2/catch_test_macros.hpp>

#include <array>
#include <vector>

#include "tactical_pathfinding.h"

TEST_CASE("movement range follows a deterministic shortest detour within AP") {
  const kr::TacticalGrid grid(3, 3);
  const std::array blocked{kr::GridCell{1, 1}};
  const kr::GridCell destination{2, 1};
  kr::TacticalUnit unit{{0, 1}, 3};

  const kr::MovementRange shortRange(grid, unit, blocked);
  CHECK_FALSE(shortRange.costTo(destination).has_value());
  CHECK(shortRange.pathTo(destination).empty());
  CHECK_FALSE(kr::tryRoute(grid, unit, shortRange.pathTo(destination), blocked));
  CHECK(unit.cell == kr::GridCell{0, 1});
  CHECK(unit.actionPoints == 3);

  unit.actionPoints = 4;
  const kr::MovementRange range(grid, unit, blocked);
  const std::vector<kr::GridCell> expected{{0, 2}, {1, 2}, {2, 2}, {2, 1}};
  const auto route = range.pathTo(destination);
  CHECK(range.costTo(destination) == 4u);
  CHECK(route == expected);
  REQUIRE(kr::tryRoute(grid, unit, route, blocked));
  CHECK(unit.cell == destination);
  CHECK(unit.actionPoints == 0);
}

TEST_CASE("committing a route is atomic when a later step fails") {
  const kr::TacticalGrid grid(5, 3);
  const std::array blocked{kr::GridCell{2, 1}};
  const std::array blockedRoute{kr::GridCell{1, 1}, kr::GridCell{2, 1}};
  const std::array jump{kr::GridCell{1, 1}, kr::GridCell{3, 1}};
  const std::array outOfBounds{kr::GridCell{1, 1}, kr::GridCell{1, -1}};
  const std::array valid{kr::GridCell{1, 1}, kr::GridCell{1, 2}};
  kr::TacticalUnit unit{{0, 1}, 2};

  for (const auto& route : {blockedRoute, jump, outOfBounds}) {
    CHECK_FALSE(kr::tryRoute(grid, unit, route, blocked));
    CHECK(unit.cell == kr::GridCell{0, 1});
    CHECK(unit.actionPoints == 2);
  }
  unit.actionPoints = 1;
  CHECK_FALSE(kr::tryRoute(grid, unit, valid, blocked));
  CHECK(unit.cell == kr::GridCell{0, 1});
  CHECK(unit.actionPoints == 1);
}

TEST_CASE("movement range respects blocked origins and wide logical indices") {
  const kr::TacticalGrid grid(100'000, 50'000);
  const kr::GridCell origin{99'999, 49'999};
  const kr::GridCell neighbor{99'998, 49'999};
  const kr::TacticalUnit unit{origin, 1};
  const std::array blocked{origin};
  const kr::MovementRange excluded(grid, unit, blocked);
  CHECK_FALSE(excluded.costTo(origin).has_value());
  CHECK(excluded.pathTo(neighbor).empty());

  const kr::MovementRange range(grid, unit, {});
  CHECK(range.costTo(origin) == 0u);
  CHECK(range.costTo(neighbor) == 1u);
  CHECK(range.pathTo(neighbor) == std::vector{neighbor});
  CHECK_FALSE(range.costTo({100'000, 49'999}).has_value());
}
