cmake_minimum_required(VERSION 3.16)
project(canopy LANGUAGES CXX)
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
set(CAPTURE_LABEL "working tree" CACHE STRING "Revision shown on the comparison")
add_subdirectory(../../.. atlas EXCLUDE_FROM_ALL)
add_executable(canopy capture.cpp)
target_compile_features(canopy PRIVATE cxx_std_17)
target_link_libraries(canopy PRIVATE atlas_handheld)
if(MSVC)
  target_compile_options(canopy PRIVATE /fp:strict)
else()
  target_compile_options(canopy PRIVATE -ffp-contract=off)
endif()
add_custom_target(compare
  COMMAND canopy
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/compare.py" "${CAPTURE_LABEL}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  VERBATIM)
add_custom_target(room
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>"
  DEPENDS canopy
  VERBATIM)
add_custom_target(plants
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --plants
  DEPENDS canopy
  VERBATIM)
add_custom_target(dispatch
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --dispatch
  DEPENDS canopy
  VERBATIM)
add_custom_target(thicket
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --thicket
  DEPENDS canopy
  VERBATIM)
add_custom_target(cadence
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --cadence
  DEPENDS canopy
  VERBATIM)
add_custom_target(native_walk
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --native
  DEPENDS canopy
  VERBATIM)
add_custom_target(cores
  COMMAND Python3::Interpreter -B "${CMAKE_CURRENT_SOURCE_DIR}/../../growth/room.py" "$<TARGET_FILE:canopy>" --cores
  DEPENDS canopy
  VERBATIM)
