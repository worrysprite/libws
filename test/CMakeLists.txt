project(libws_tests)

find_package(Catch2 3 CONFIG REQUIRED)

# 显式源列表（替代 AUX_SOURCE_DIRECTORY）；legacy 演示与 Catch unit/integration 并存
set(libws_test_sources
	src/TestCore.cpp
	src/TestDatabase.cpp
	src/main.cpp
	unit/smoke.cpp
	unit/test_bytearray.cpp
	unit/test_ringbuffer.cpp
	unit/test_string.cpp
	unit/test_event.cpp
	integration/test_socket_loopback.cpp
	integration/test_db_contracts.cpp
)

add_executable(${PROJECT_NAME} ${libws_test_sources})
target_compile_definitions(${PROJECT_NAME}
	PRIVATE
		"LIBWS_TEST_FIXTURES_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\""
)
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

# 可选套件：需环境变量或手动跑二进制；默认 DISABLED，不挡默认 ctest 闸门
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

# [net] 环回已实现；仍 DISABLED，避免默认 ctest 依赖本机网络栈；手动或 CI net job 启用
add_test(NAME libws_net COMMAND ${PROJECT_NAME} "[net]")
set_tests_properties(libws_net PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
	LABELS "net"
	DISABLED TRUE
)
