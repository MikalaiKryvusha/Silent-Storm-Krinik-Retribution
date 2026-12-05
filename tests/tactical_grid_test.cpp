#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "tactical_grid.h"

TEST_CASE("tactical grid indexes a rectangular map in row order") {
  const kr::TacticalGrid grid(5, 3);

  CHECK(grid.indexOf({0, 0}) == 0);
  CHECK(grid.indexOf({0, 1}) == 5);
  CHECK(grid.indexOf({4, 2}) == 14);

  for (std::uint64_t index = 0; index < 15; ++index) {
    const auto cell = grid.cellAt(index);
    REQUIRE(cell.has_value());
    CHECK(grid.indexOf(*cell) == index);
  }
  CHECK(grid.cellAt(14) == kr::GridCell{4, 2});
}

TEST_CASE("tactical grid rejects addresses outside its rectangle") {
  const kr::TacticalGrid grid(5, 3);

  for (const kr::GridCell cell : {kr::GridCell{-1, 0}, {0, -1}, {5, 0}, {0, 3}}) {
    CHECK_FALSE(grid.contains(cell));
    CHECK_FALSE(grid.indexOf(cell).has_value());
  }
  CHECK_FALSE(grid.cellAt(15).has_value());
  CHECK_FALSE(grid.cellAt(std::numeric_limits<std::uint64_t>::max()).has_value());
}

TEST_CASE("tactical grids with nonpositive dimensions have no cells") {
  for (const kr::TacticalGrid grid : {kr::TacticalGrid{0, 3}, {5, 0}, {-1, 3}, {5, -1}}) {
    CHECK_FALSE(grid.indexOf({0, 0}).has_value());
    CHECK_FALSE(grid.cellAt(0).has_value());
  }
}

TEST_CASE("tactical grid indices are independent of pointer width") {
  const kr::TacticalGrid grid(100'000, 50'000);
  const kr::GridCell last{99'999, 49'999};

  CHECK(grid.indexOf(last) == 4'999'999'999ULL);
  CHECK(grid.cellAt(4'999'999'999ULL) == last);
  CHECK_FALSE(grid.cellAt(5'000'000'000ULL).has_value());
}
