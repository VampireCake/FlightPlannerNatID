set(FLIGHTPLANNER_NAME appFlightPlanner)

file(GLOB FLIGHTPLANNER_SOURCES ${CMAKE_CURRENT_LIST_DIR}/src/*.cpp)
file(GLOB FLIGHTPLANNER_INCS ${CMAKE_CURRENT_LIST_DIR}/src/*.h)
file(GLOB FLIGHTPLANNER_INC_TD ${NATID_SDK_INC}/td/*.h)
file(GLOB FLIGHTPLANNER_INC_GUI ${NATID_SDK_INC}/gui/*.h)
file(GLOB FLIGHTPLANNER_INC_DP ${NATID_SDK_INC}/dp/*.h)

#ikona aplikacije
set(FLIGHTPLANNER_PLIST ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/AppIcon.plist)
if (WIN32)
	set(FLIGHTPLANNER_WINAPP_ICON ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/winAppIcon.rc)
else()
	set(FLIGHTPLANNER_WINAPP_ICON ${CMAKE_CURRENT_LIST_DIR}/res/appIcon/winAppIcon.cpp)
endif()

add_executable(${FLIGHTPLANNER_NAME} ${FLIGHTPLANNER_INCS} ${FLIGHTPLANNER_SOURCES} ${FLIGHTPLANNER_INC_TD}
	${FLIGHTPLANNER_INC_GUI} ${FLIGHTPLANNER_INC_DP} ${FLIGHTPLANNER_WINAPP_ICON})

source_group("inc"		FILES ${FLIGHTPLANNER_INCS})
source_group("inc\\td"	FILES ${FLIGHTPLANNER_INC_TD})
source_group("inc\\gui"	FILES ${FLIGHTPLANNER_INC_GUI})
source_group("inc\\dp"	FILES ${FLIGHTPLANNER_INC_DP})
source_group("src"		FILES ${FLIGHTPLANNER_SOURCES})

target_link_libraries(${FLIGHTPLANNER_NAME}
	debug ${MU_LIB_DEBUG} debug ${NATGUI_LIB_DEBUG} debug ${DP_LIB_DEBUG}
	optimized ${MU_LIB_RELEASE} optimized ${NATGUI_LIB_RELEASE} optimized ${DP_LIB_RELEASE})

setTargetPropertiesForGUIApp(${FLIGHTPLANNER_NAME} ${FLIGHTPLANNER_PLIST})
setAppIcon(${FLIGHTPLANNER_NAME} ${CMAKE_CURRENT_LIST_DIR})

# Common.cmake na Windowsu argument -devResPath uzima iz ove promjenljive
set(DevResPathLoc ${CMAKE_CURRENT_LIST_DIR})
setIDEPropertiesForGUIExecutable(${FLIGHTPLANNER_NAME} ${CMAKE_CURRENT_LIST_DIR})
setPlatformDLLPath(${FLIGHTPLANNER_NAME})
if (WIN32)
	set_target_properties(${FLIGHTPLANNER_NAME} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}")
	set_property(DIRECTORY ${CMAKE_CURRENT_LIST_DIR} PROPERTY VS_STARTUP_PROJECT ${FLIGHTPLANNER_NAME})
	if (NOT EXISTS "${NATID_SDK_BIN}/GTK/gtk-4-1.dll")
		message(WARNING "Nedostaje ${NATID_SDK_BIN}/GTK. Program se nece pokrenuti (greska 0xc0000135). GTK folder je u arhivi natIDSDKAllInOne_win_x64_* na https://github.com/idzafic/natID/releases.")
	endif()
	# MSI iz Visual Studija: izaberi Release, pa Build na projektu "setup"
	add_custom_target(setup
		COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${CMAKE_CURRENT_LIST_DIR}/setup/makeSetup.ps1" -SkipBuild
		VERBATIM)
	add_dependencies(setup ${FLIGHTPLANNER_NAME})
endif()
