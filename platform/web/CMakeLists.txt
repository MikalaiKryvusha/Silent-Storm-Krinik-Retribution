add_executable(kr main.cpp grid_renderer.cpp webgpu_capability.cpp)
target_link_libraries(kr PRIVATE kr_core)
if(KR_TERRAIN_SOURCE)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-texture" terrain-texture)
  target_sources(kr PRIVATE terrain_material.cpp)
  target_compile_definitions(kr PRIVATE KR_REFERENCE_MATERIAL)
  target_link_libraries(kr PRIVATE kr_terrain_texture)
  target_link_options(kr PRIVATE "--preload-file" "${KR_TERRAIN_ASSET}@/Textures/1971")
  set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_TERRAIN_ASSET}")
endif()
if(KR_TERRAIN_MESH_SOURCE)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-mesh" terrain-mesh)
  target_sources(kr PRIVATE terrain_view.cpp)
  target_compile_definitions(kr PRIVATE KR_REFERENCE_TERRAIN)
  target_link_libraries(kr PRIVATE kr_terrain_mesh)
  foreach(file cells.txt height.u16le average.rgba8)
    target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_TERRAIN_GRIDS}/${file}@/terrain/${file}'")
    set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_TERRAIN_GRIDS}/${file}")
  endforeach()
endif()
target_compile_options(kr PRIVATE --use-port=emdawnwebgpu)
target_link_options(kr PRIVATE
  --use-port=emdawnwebgpu
  -sWASM=1
  -sALLOW_MEMORY_GROWTH=1
  -sASSERTIONS=1
)
set_target_properties(kr PROPERTIES
  OUTPUT_NAME kr
  SUFFIX .js
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
add_custom_command(TARGET kr POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_SOURCE_DIR}/web/index.html $<TARGET_FILE_DIR:kr>/index.html
)
