set(STATIC_ASSETS "${PROJECT_SOURCE_DIR}/Resources/examples/nom_state_transition")

file(GLOB STATE_TRANSITION_ASSET_FILES "${STATIC_ASSETS}/*")

# nom_state_transition example - demonstrate the nomlib state stack and a
# fade transition overlay.

add_executable(nom_state_transition
  WIN32 # Link SDL2main over WinMain
  MACOSX_BUNDLE
  app.cpp
  ${STATE_TRANSITION_ASSET_FILES}
)

set_target_properties(nom_state_transition
  PROPERTIES
    INSTALL_RPATH "$ORIGIN/../lib"
    INSTALL_RPATH_USE_LINK_PATH TRUE
)

if(APPLE)
  set_rpath(nom_state_transition "@loader_path/../Frameworks;@loader_path/../lib;@loader_path")
else()
  # Use standard Unix file hier layout for run path
  set_rpath(nom_state_transition "@origin/../lib")
endif()

target_include_directories(nom_state_transition
  PUBLIC
    ${PROJECT_SOURCE_DIR}/include # include/nomlib
)

target_link_libraries(nom_state_transition
  PRIVATE
    $<TARGET_NAME_IF_EXISTS:SDL2::SDL2main>
    $<IF:$<TARGET_EXISTS:SDL2::SDL2>,SDL2::SDL2,SDL2::SDL2-static>
  PUBLIC
    nomlib-core
    nomlib-graphics
    nomlib-math
    nomlib-system
)

if(STATIC_ASSETS)
  add_custom_command(TARGET nom_state_transition POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${STATIC_ASSETS}"
      "$<TARGET_FILE_DIR:nom_state_transition>/Resources/examples/nom_state_transition"
  )
endif()

install(TARGETS nom_state_transition
  # EXPORT examples
  DESTINATION ${CMAKE_INSTALL_BINDIR}
  COMPONENT Examples
)

install_resource_dir(
  "${STATIC_ASSETS}"
  "${CMAKE_INSTALL_DATADIR}/nomlib/Resources/examples/nom_state_transition"
)

copy_framework_dep(nom_state_transition
  nomlib-core
  nomlib-graphics
  nomlib-math
  nomlib-system
)
