# *************************************************************
#     ABSTRACT: CMakeLists.txt

#     DESCRIPTION:

#         Sets up the system architecture, build configuration

# # *************************************************************
#     RESPONSIBILITIES:
#         This file builds the application and tells the compiler where to 
#         find and include the dependencies and libraries.
#         Components: CrowCPP Framework, MySQL Connector/C++, Multi-threaded Event Loop

# # *************************************************************
# REVISION HISTORY ABSTRACT

# PROGRAMMER: Kristofer Starkov
# 21OCT2026:  Researched and Authored the CMakeLists.txt file to
#             establish the Crow, Boost, Ubuntu & MySQL build configuration.

# PROGRAMMER: Kristofer Starkov
# 24OCT2026:  Added an Abstract to this file.

# PROGRAMMER: Kristofer Starkov
# 8NOV2026:   Updated the add_executable() to include the new paths and class files.

# PROGRAMMER: Rishi Kathram
# 11NOV2026:  Added SessionManager and Friendship files
#             to the add_executable() configuration.
#             Added OpenSSL dependency for session
#             token generation.

# PROGRAMMER: Rishi Kathram
# 11NOV2026:  Added MessageController.cpp and
#             MessageController.hpp to the
#             backend build configuration.

# PROGRAMMER: Kristofer Starkov
# 14NOV2026:  Resolved merge conflicts
#             Removed redundant .hpp file paths from 'build_executable'

# PROGRAMMER: Kristofer Starkov
# 18NOV2026:  Added MediaStorage.cpp and MediaRoutes.cpp to executable

# PROGRAMMER: Kristofer Starkov
# 21NOV2026:  Added Media.cpp to executable.

# # *************************************************************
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
find_package(OpenSSL REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQL_CLIENT REQUIRED mysqlclient)

# Build executable
add_executable(${PROJECT_NAME}
    main.cpp
    database/Database.cpp
    models/User.cpp
    models/Post.cpp
    models/Comment.cpp
    models/Friendship.cpp
    models/Media.cpp
    routes/AuthRoutes.cpp
    routes/ProfileRoutes.cpp
    routes/FriendshipRoutes.cpp
    routes/PostRoutes.cpp
    routes/CommentRoutes.cpp
    routes/MediaRoutes.cpp
    auth/SessionManager.cpp
    MessageController.cpp
    storage/MediaStorage.cpp
)

# expose the header paths for compilation
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${MYSQL_CLIENT_INCLUDE_DIRS}
)
# link these libraries to the executable
target_link_libraries(${PROJECT_NAME}
    Crow::Crow
    Boost::boost
    Threads::Threads
    ${MYSQL_CLIENT_LIBRARIES}
    mysqlcppconn
    OpenSSL::Crypto
)