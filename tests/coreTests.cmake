# Testovi koriste isti kod kao aplikacija i pravi natID dataProvider
set(CORETESTS_SRC ${CMAKE_CURRENT_LIST_DIR}/../src)
add_executable(coreTests ${CMAKE_CURRENT_LIST_DIR}/CoreTests.cpp
	${CORETESTS_SRC}/Format.cpp ${CORETESTS_SRC}/TripPlanner.cpp ${CORETESTS_SRC}/PlaceCatalog.cpp
	${CORETESTS_SRC}/Csv.cpp ${CORETESTS_SRC}/Database.cpp ${CORETESTS_SRC}/ShareCode.cpp)
target_link_libraries(coreTests
	debug ${MU_LIB_DEBUG} debug ${DP_LIB_DEBUG}
	optimized ${MU_LIB_RELEASE} optimized ${DP_LIB_RELEASE})
setIDEPropertiesForExecutable(coreTests)
if (WIN32)
	set_target_properties(coreTests PROPERTIES VS_DEBUGGER_COMMAND_ARGUMENTS "${CMAKE_CURRENT_LIST_DIR}/../res/data")
endif()
