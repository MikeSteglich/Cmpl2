# XlsData library: a static library for cmpl, or a shared one / WebAssembly for Cmpl Studio (-DXLSDATA_SHARED=ON)
cmake_minimum_required(VERSION 3.16)
project(xlsdata CXX C)

option(XLSDATA_SHARED "shared library instead of a static one" OFF)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(EMSCRIPTEN)
  add_compile_options(-fexceptions)
  add_link_options(-fexceptions)
endif()

set(CMAKE_POLICY_VERSION_MINIMUM 3.5) # miniz 3.0.2 asks for an older version
include(FetchContent)
foreach(o CREATE_DOCS BUILD_SAMPLES BUILD_TESTS BUILD_BENCHMARKS)
  set(OPENXLSX_${o} OFF CACHE BOOL "" FORCE)
endforeach()
set(OPENXLSX_LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
FetchContent_Declare(openxlsx
  GIT_REPOSITORY https://github.com/troldal/OpenXLSX.git
  GIT_TAG c1220f3e0dc570f96fae456e69ac2eb13aa65f4d)
FetchContent_MakeAvailable(openxlsx)

if(EMSCRIPTEN)
  add_executable(xlsdata xlsdata.cpp xlsfile.cpp ../CommonData/JsonValue.cc)
  target_link_options(xlsdata PRIVATE -sMODULARIZE=1 -sEXPORT_NAME=createXlsData
    -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web,node
    -sEXPORTED_FUNCTIONS=_xd_plan,_xd_read,_xd_cmpldata,_xd_solution,_xd_write,_xd_free,_malloc,_free
    -sEXPORTED_RUNTIME_METHODS=UTF8ToString,stringToNewUTF8,HEAPU8,HEAP32)
elseif(XLSDATA_SHARED)
  add_library(xlsdata SHARED xlsdata.cpp xlsfile.cpp ../CommonData/JsonValue.cc)
  set_target_properties(xlsdata PROPERTIES CXX_VISIBILITY_PRESET hidden)
else()
  # one archive with everything, so that the makefile of cmpl links a single file
  add_library(xlsdata STATIC xlsdata.cpp xlsfile.cpp ../CommonData/JsonValue.cc
    $<TARGET_OBJECTS:OpenXLSX> $<TARGET_OBJECTS:pugixml-static> $<TARGET_OBJECTS:miniz>)
  if(TARGET nowide) # Windows: file names in UTF-8
    target_sources(xlsdata PRIVATE $<TARGET_OBJECTS:nowide>)
  endif()
  target_compile_definitions(xlsdata PUBLIC XLSDATA_STATIC)
  set_target_properties(xlsdata PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
target_link_libraries(xlsdata PRIVATE OpenXLSX::OpenXLSX pugixml-static) # pugixml comes with OpenXLSX
