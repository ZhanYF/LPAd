cmake_minimum_required(VERSION 3.20)
set(PROJECT_NAME LPAd)
project(LPAd)

include(FindPkgConfig)
set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 20)

option(LPAD_ENABLE_GBINDER "Build the gbinder modem driver" OFF)
option(LPAD_ENABLE_MBIM "Build the MBIM modem driver" OFF)

if (NOT LPAD_ENABLE_GBINDER AND NOT LPAD_ENABLE_MBIM)
	message(FATAL_ERROR "At least one modem driver must be enabled")
endif ()

set(LPAC_DYNAMIC_LIBEUICC ON)
set(LPAC_BUILD_LIBRARY ON)
add_subdirectory(lpac)

find_package(sdbus-c++ REQUIRED)
pkg_check_modules(CURL REQUIRED libcurl)

if (LPAD_ENABLE_GBINDER)
    pkg_check_modules(GBINDER REQUIRED libgbinder)
	pkg_check_modules(GLIB REQUIRED glib-2.0)
endif ()

if (LPAD_ENABLE_MBIM)
	pkg_check_modules(MBIM REQUIRED mbim-glib)
endif ()

add_subdirectory(drivers)

add_executable(${PROJECT_NAME} main.cpp lpa.cpp curl.cpp threadpool.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE SDBusCpp::sdbus-c++ euicc lpad-drivers ${CURL_LIBRARIES})
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/lpac/euicc ${CMAKE_CURRENT_SOURCE_DIR}/include ${CURL_INCLUDE_DIRS})