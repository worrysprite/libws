project(libws_tests)

aux_source_directory(${PROJECT_SOURCE_DIR}/src test_src)

add_executable(${PROJECT_NAME} ${test_src})
target_link_libraries(${PROJECT_NAME}
	PRIVATE
		wsCore
		wsDatabase
		wsNetwork
)

if (CMAKE_COMPILER_IS_GNUCXX)
	target_link_libraries(${PROJECT_NAME} PRIVATE dl)
endif()

add_test(NAME libws_core COMMAND ${PROJECT_NAME})
set_tests_properties(libws_core PROPERTIES
	WORKING_DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>
)
