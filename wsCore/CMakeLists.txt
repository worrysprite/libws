project(wsCore)

aux_source_directory(${PROJECT_SOURCE_DIR}/src wscore_src)
add_library(${PROJECT_NAME} ${wscore_src})

target_link_libraries(${PROJECT_NAME}
	PUBLIC
		spdlog::spdlog
		OpenSSL::SSL
		OpenSSL::Crypto
		Threads::Threads
)

if (UNIX AND NOT APPLE)
	find_library(LIBWS_UUID_LIBRARY NAMES uuid)
	if (NOT LIBWS_UUID_LIBRARY)
		message(FATAL_ERROR "未找到 libuuid，请安装 uuid-dev / libuuid-devel")
	endif ()
	target_link_libraries(${PROJECT_NAME} PUBLIC ${LIBWS_UUID_LIBRARY})
endif ()
