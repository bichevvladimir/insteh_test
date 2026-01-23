cmake_minimum_required(VERSION 3.25)

if(NOT CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER gcc)
endif()
if(NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER g++)
endif()

project(InstehTestApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(serverapp src/server_app.cpp)
add_executable(clientapp src/client_app.cpp)

find_package(Threads REQUIRED)
target_link_libraries(serverapp PRIVATE Threads::Threads)

install(TARGETS serverapp clientapp DESTINATION .)
install(FILES src/instehtestapp.sh
	DESTINATION .
	PERMISSIONS
		OWNER_READ OWNER_WRITE OWNER_EXECUTE)

add_custom_command(
    TARGET serverapp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/src/instehtestapp.sh
            $<TARGET_FILE_DIR:serverapp>/instehtestapp.sh
)

