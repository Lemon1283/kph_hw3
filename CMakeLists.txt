cmake_minimum_required(VERSION 3.18)
project(VyshBuild LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Threads REQUIRED)

set(HEADERS "${CMAKE_BINARY_DIR}/vendor" CACHE PATH "Directory for pinned HTTP and JSON headers")
function(header path url hash)
    get_filename_component(parent "${HEADERS}/${path}" DIRECTORY)
    file(MAKE_DIRECTORY "${parent}")
    file(DOWNLOAD "${url}" "${HEADERS}/${path}" TLS_VERIFY ON EXPECTED_HASH SHA256=${hash})
endfunction()
header(httplib.h https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.18.3/httplib.h
       a0a0c13dc086663863dbe6730a19716f7d3744904b6205496e8301750814dbd5)
header(nlohmann/json.hpp https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp
       9bea4c8066ef4a1c206b2be5a36302f8926f7fdc6087af5d20b417d0cf103ea6)

foreach(service gateway store analyze)
    add_executable(${service} src/${service}.cpp)
    target_include_directories(${service} SYSTEM PRIVATE ${HEADERS})
    target_link_libraries(${service} PRIVATE Threads::Threads)
endforeach()
