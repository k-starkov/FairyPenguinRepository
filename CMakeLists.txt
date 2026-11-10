
# *************************************************************
#     ABSTRACT: CMakeLists.txt
#
#     DESCRIPTION:
#
#         Sets up the system architecture, build configuration
#
# *************************************************************
#     RESPONSIBILITIES:
#         This file builds the application and tells the compiler where to
#         find and include the dependencies and libraries.
#         Components: CrowCPP Framework, MySQL Connector/C++, Multi-threaded Event Loop
#
# *************************************************************
# REVISION HISTORY ABSTRACT
#a
# PROGRAMMER: Kristofer Starkov
# 21OCT2026:  Researched and Authored the CMakeLists.txt file to
#             establish the Crow, Boost, Ubuntu & MySQL build configuration.
#
# PROGRAMMER: Kristofer Starkov
# 24OCT2026:  Added an Abstract to this file.
#
# PROGRAMMER: Kristofer Starkov
# 8NOV2026:   Updated the build configuration for modular files.
#
# PROGRAMMER: Rishi Kathram
# 8NOV2026:   Added MessageController.cpp for instant messaging.
#
# *************************************************************

# PROGRAMMER: Kristofer Starkov
# 8NOV2026:   Updated the add_executable() to include the new paths and class files.

# # *************************************************************

# PROGRAMMER: Rishi Kathram
# 9NOV2026:   Added Friendship.cpp to the build configuration.

cmake_minimum_required(VERSION 3.14)
project(VibeNestBackend)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
add_executable(${PROJECT_NAME}
    main.cpp
    database/Database.cpp
    models/User.cpp
    models/Friendship.cpp
    routes/UserRoutes.cpp
    routes/FriendshipRoutes.cpp
    MessageController.cpp
)

# Expose the header paths for compilation
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${MYSQL_CLIENT_INCLUDE_DIRS}
)

# Link libraries to the executable
target_link_libraries(${PROJECT_NAME}
    Crow::Crow
    Boost::boost
    Threads::Threads
    ${MYSQL_CLIENT_LIBRARIES}
    mysqlcppconn
)
