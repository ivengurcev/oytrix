add_executable(oytrix-cli
    src/main.cpp
	src/settings.cpp
)

target_link_libraries(oytrix-cli PRIVATE
    oytrix-core
)
