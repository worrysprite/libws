project(wsNetwork)

aux_source_directory(${PROJECT_SOURCE_DIR}/src wsNetwork_src)
add_library(${PROJECT_NAME} ${wsNetwork_src})

target_link_libraries(${PROJECT_NAME}
	PUBLIC
		wsCore
		spdlog::spdlog
		CURL::libcurl
		Threads::Threads
)
