project(libws_tests)

find_package(Catch2 3 CONFIG REQUIRED)

# 显式源列表（替代 AUX_SOURCE_DIRECTORY）；legacy Test*.cpp 与 Catch unit 并存
set(libws_test_sources
	src/TestCore.cpp
	src/TestDatabase.cpp
	src/TestNetwork.cpp
	src/main.cpp
	unit/smoke.cpp
	unit/test_bytearray.cpp
	unit/test_ringbuffer.cpp
	unit/test_string.cpp
	unit/test_event.cpp
)

add_executable(${PROJECT_NAME} ${libws_test_sources})
target_link_libraries(${PROJECT_NAME}
	PRIVATE
		wsCore
		wsDatabase
		wsNetwork
		Catch2::Catch2WithMain
)

if (CMAKE_COMPILER_IS_GNUCXX)
	target_link_libraries(${PROJECT_NAME} PRIVATE dl)
endif()

# 默认 CI / 本地闸门：仅 [core]，无 MySQL / 长跑 Timer
add_test(NAME libws_unit COMMAND ${PROJECT_NAME} "[core]")
set_tests_properties(libws_unit PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
	LABELS "unit;core"
)

# 可选套件：需环境变量或手动跑二进制；默认 DISABLED，不挡 ctest
add_test(NAME libws_db COMMAND ${PROJECT_NAME} "[db]")
set_tests_properties(libws_db PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
	LABELS "db"
	DISABLED TRUE
)

add_test(NAME libws_timer COMMAND ${PROJECT_NAME} "[timer]")
set_tests_properties(libws_timer PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
	LABELS "timer"
	DISABLED TRUE
)

add_test(NAME libws_net COMMAND ${PROJECT_NAME} "[net]")
set_tests_properties(libws_net PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
	LABELS "net"
	DISABLED TRUE
)
