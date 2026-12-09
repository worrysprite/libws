project(wsDatabase)

aux_source_directory(${PROJECT_SOURCE_DIR}/src wsdatabase_src)
add_library(${PROJECT_NAME} ${wsdatabase_src})

target_link_libraries(${PROJECT_NAME}
	PUBLIC
		wsCore
		${LIBWS_MYSQL_TARGET}
		spdlog::spdlog
)
