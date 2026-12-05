add_library(kr_core STATIC kr_core.cpp tactical_grid.cpp tactical_movement.cpp tactical_pathfinding.cpp)
target_include_directories(kr_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
