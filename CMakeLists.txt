cmake_minimum_required(VERSION 3.18)

set(SOLUTION_NAME FlightPlannerSol)

#BEGIN zajednicki dio kao u natID primjerima
project(${SOLUTION_NAME} VERSION 1.0.0)
set(SOURCE_ROOT ${CMAKE_CURRENT_LIST_DIR})
if (WIN32)
	set(HOME_ROOT $ENV{USERPROFILE})
	string(REPLACE "\\" "/" HOME_ROOT "${HOME_ROOT}")
else()
	set(HOME_ROOT $ENV{HOME})
endif()

# natID SDK nije dio repozitorija. Druga lokacija: -DNATID_SDK_ROOT=C:/putanja/natID.SDK
set(NATID_SDK_ROOT "${HOME_ROOT}/natID.SDK" CACHE PATH "Folder natID.SDK")
if (NOT EXISTS "${NATID_SDK_ROOT}/DevEnv/Common.cmake")
	message(FATAL_ERROR "natID SDK nije pronadjen u '${NATID_SDK_ROOT}'. Zadaj putanju sa -DNATID_SDK_ROOT=...")
endif()
include(${NATID_SDK_ROOT}/DevEnv/Common.cmake)
#END zajednicki dio

include(${NATID_SDK_ROOT}/DevEnv/natGUI.cmake)
include(${NATID_SDK_ROOT}/DevEnv/DataProvider.cmake)

if (NOT EXISTS "${NATGUI_LIB_RELEASE}")
	message(FATAL_ERROR "Nedostaje ${NATGUI_LIB_RELEASE}. Preuzmi bin_* arhivu sa https://github.com/idzafic/natID/releases i raspakuj je u natID.SDK/bin.")
endif()

# Izlaz ostaje u build folderu projekta, pa RAM disk nije potreban
foreach(KIND RUNTIME LIBRARY ARCHIVE PDB COMPILE_PDB)
	set(CMAKE_${KIND}_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_BINARY_DIR}/Debug")
	set(CMAKE_${KIND}_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_BINARY_DIR}/Release")
endforeach()

if (WIN32)
	add_compile_definitions(NOMINMAX)	# std::min i std::max umjesto makroa iz Windows.h
endif()
if (MSVC)
	add_compile_options(/utf-8)			# izvorni kod je UTF-8 bez BOM-a
	add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

include(flightPlanner.cmake)

option(FLIGHTPLANNER_BUILD_TESTS "Napravi i testove logike i baze" OFF)
if (FLIGHTPLANNER_BUILD_TESTS)
	include(tests/coreTests.cmake)
endif()
