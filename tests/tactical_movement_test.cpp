#include <catch2/catch_test_macros.hpp>

#include "tactical_movement.h"

TEST_CASE("a tactical unit spends one action point on each orthogonal step") {
  const kr::TacticalGrid grid(5, 3);

  for (const kr::GridCell destination : {kr::GridCell{0, 1}, {2, 1}, {1, 0}, {1, 2}}) {
    kr::TacticalUnit unit{{1, 1}, 2};
    CHECK(kr::canStep(grid, unit, destination));
    REQUIRE(kr::tryStep(grid, unit, destination));
    CHECK(unit.cell == destination);
    CHECK(unit.actionPoints == 1);
  }
}

TEST_CASE("a tactical unit stops moving at zero action points") {
  const kr::TacticalGrid grid(5, 3);
  kr::TacticalUnit unit{{1, 1}, 1};

  REQUIRE(kr::tryStep(grid, unit, {2, 1}));
  CHECK(unit.actionPoints == 0);
  CHECK_FALSE(kr::canStep(grid, unit, {3, 1}));
  CHECK_FALSE(kr::tryStep(grid, unit, {3, 1}));
  CHECK(unit.cell == kr::GridCell{2, 1});
  CHECK(unit.actionPoints == 0);
}

TEST_CASE("rejected moves preserve the tactical unit state") {
  const kr::TacticalGrid grid(5, 3);
  kr::TacticalUnit unit{{0, 1}, 3};

  for (const kr::GridCell destination : {kr::GridCell{-1, 1}, {0, 1}, {1, 2}, {2, 1}, {0, 3}}) {
    CHECK_FALSE(kr::canStep(grid, unit, destination));
    CHECK_FALSE(kr::tryStep(grid, unit, destination));
    CHECK(unit.cell == kr::GridCell{0, 1});
    CHECK(unit.actionPoints == 3);
  }

  kr::TacticalUnit outside{{-1, 1}, 3};
  CHECK_FALSE(kr::tryStep(grid, outside, {0, 1}));
  CHECK(outside.cell == kr::GridCell{-1, 1});
  CHECK(outside.actionPoints == 3);
}
