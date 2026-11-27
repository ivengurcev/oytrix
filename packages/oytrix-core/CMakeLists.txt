add_library(oytrix-core STATIC
	src/version.cpp
)

target_include_directories(oytrix-core PUBLIC
	include
)

find_package(CURL REQUIRED)

target_link_libraries(oytrix-core PRIVATE
	CURL::libcurl
)
