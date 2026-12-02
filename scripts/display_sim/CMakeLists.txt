cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(sofle_display_preview)
set(display_src ${CMAKE_CURRENT_SOURCE_DIR}/../../src)
target_include_directories(app PRIVATE ${display_src})
target_sources(app PRIVATE main.c framebuffer.c
  ${display_src}/left_view.c ${display_src}/right_scene.c)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../../config/eyelash_sofle.conf" goal
  REGEX "^CONFIG_NICE_VIEW_GEM_WPM_FIXED_RANGE_MAX=[1-9][0-9]*$")
if(NOT goal)
  message(FATAL_ERROR "Missing WPM range in eyelash_sofle.conf")
endif()
string(REPLACE "CONFIG_NICE_VIEW_GEM_WPM_FIXED_RANGE_MAX" "PREVIEW_WPM_GOAL" goal "${goal}")
target_compile_definitions(app PRIVATE ${goal})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/../../config/eyelash_sofle.conf")
