add_executable(kr main.cpp grid_renderer.cpp webgpu_capability.cpp)
target_link_libraries(kr PRIVATE kr_core)
if(KR_TERRAIN_SOURCE)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-texture" terrain-texture)
  target_sources(kr PRIVATE terrain_asset.cpp)
  target_link_libraries(kr PRIVATE kr_terrain_texture)
  target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_TERRAIN_ASSETS}/1971@/Textures/1971'")
  set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_TERRAIN_ASSETS}/1971")
endif()
if(KR_TERRAIN_SOURCE AND NOT KR_TERRAIN_MESH_SOURCE)
  target_sources(kr PRIVATE terrain_material.cpp)
  target_compile_definitions(kr PRIVATE KR_REFERENCE_MATERIAL)
endif()
if(KR_TERRAIN_MESH_SOURCE)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/saved-scene" saved-scene)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-mesh" terrain-mesh)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-holes" terrain-holes)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/terrain-layout" terrain-layout)
  add_subdirectory("${CMAKE_SOURCE_DIR}/port/scene-camera-projection" mission-projection)
  target_sources(kr PRIVATE terrain_view.cpp)
  target_compile_definitions(kr PRIVATE KR_REFERENCE_TERRAIN)
  target_link_libraries(kr PRIVATE kr_terrain_holes kr_terrain_layout kr_mission_projection kr_saved_scene)
  foreach(id 1716 1913)
    target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_TERRAIN_ASSETS}/${id}@/Textures/${id}'")
    set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_TERRAIN_ASSETS}/${id}")
  endforeach()
  foreach(file camera.txt mission.sav)
    target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_TERRAIN_GRIDS}/${file}@/terrain/${file}'")
    set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_TERRAIN_GRIDS}/${file}")
  endforeach()
  if(KR_ENTRANCE_SCRIPT)
    add_subdirectory("${CMAKE_SOURCE_DIR}/port/scene-script" scene-script)
    target_compile_definitions(kr PRIVATE KR_ENTRANCE_SCRIPT)
    target_link_libraries(kr PRIVATE kr_scene_script)
    foreach(file entrance.lua objects.txt)
      target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_ENTRANCE_SCRIPT}/${file}@/script/${file}'")
      set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_ENTRANCE_SCRIPT}/${file}")
    endforeach()
  endif()
  if(KR_ACTOR_ASSETS)
    add_subdirectory("${CMAKE_SOURCE_DIR}/port/actor-geometry" actor-geometry)
    add_subdirectory("${CMAKE_SOURCE_DIR}/port/actor-pose" actor-pose)
    add_subdirectory("${CMAKE_SOURCE_DIR}/port/stance" stance)
    # actor_view describes Fritz as a SquadActor; the squad record type lives in port/scene-squad.
    add_subdirectory("${CMAKE_SOURCE_DIR}/port/scene-squad" scene-squad)
    target_compile_definitions(kr PRIVATE KR_REFERENCE_ACTOR)
    target_sources(kr PRIVATE actor_view.cpp)
    target_link_libraries(kr PRIVATE kr_actor_geometry kr_actor_pose kr_stance kr_scene_squad)
    foreach(file placement.txt stance.txt Geometries/1793 Geometries/67329 Geometries/132865 Geometries/198401
                 Binds/1793 Skeletons/8 Animations/687 Animations/685 Textures/1882 Textures/6761 Textures/1884 Textures/1885
                 Fritz/face.geom Fritz/glasses-frame.geom Fritz/glasses-lenses.geom Textures/2176 Textures/2198 Textures/2197)
      target_link_options(kr PRIVATE "SHELL:--preload-file '${KR_ACTOR_ASSETS}/${file}@/${file}'")
      set_property(TARGET kr APPEND PROPERTY LINK_DEPENDS "${KR_ACTOR_ASSETS}/${file}")
    endforeach()
  endif()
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
