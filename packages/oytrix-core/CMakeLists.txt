add_library(oytrix-core STATIC
	src/version.cpp
	src/http.cpp
	src/matrix.cpp
	src/client.cpp
	src/session.cpp
)

target_include_directories(oytrix-core PUBLIC
	include
)

find_package(CURL REQUIRED)
find_package(Boost REQUIRED COMPONENTS json)
target_link_libraries(oytrix-core PRIVATE
	CURL::libcurl
	Boost::json
)
