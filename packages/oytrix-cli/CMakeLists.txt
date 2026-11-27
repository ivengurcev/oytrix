add_executable(oytrix-cli
    src/main.cpp
)

target_link_libraries(oytrix-cli PRIVATE
    oytrix-core
)
