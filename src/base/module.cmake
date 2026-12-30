if(CMAKE_SYSTEM_NAME STREQUAL Windows)
	target_link_libraries(base PRIVATE platform)
endif()
