cmake_minimum_required(VERSION 3.14)
project(VibeNestBackend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON )

# Force Crow to use Boost instead of the default standalone Asio
set(CROW_USE_BOOST ON CACHE INTERNAL "")

# Download Crow automatically from GitHub
include(FetchContent)
FetchContent_Declare(
    Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.3.4
)
FetchContent_MakeAvailable(Crow)

# Find dependencies inside the Ubuntu container
find_package(Threads REQUIRED)
find_package(Boost REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQL_CLIENT REQUIRED mysqlclient)

# Build executable
add_executable(${PROJECT_NAME} main.cpp)

# link these libraries to the executable
target_include_directories(${PROJECT_NAME} PRIVATE ${MYSQL_CLIENT_INCLUDE_DIRS})
target_link_libraries(${PROJECT_NAME}
    Crow::Crow
    Boost::boost
    Threads::Threads
    ${MYSQL_CLIENT_LIBRARIES}
    mysqlcppconn
)