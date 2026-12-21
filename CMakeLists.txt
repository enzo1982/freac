# CMake build for fre:ac v1.1

# The range selects the policies of up to CMake 4.5. Versions before 3.12 only
# see the 3.3, while CMake 4 refuses projects without a maximum of at least 3.5.
cmake_minimum_required(VERSION 3.3...4.5)

set(CMAKE_USER_MAKE_RULES_OVERRIDE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CompilerDefaults.cmake")

# These need to be known before the compilers are initialized.
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ToolchainDefaults.cmake")

project(freac LANGUAGES C CXX)

# Show components and tests in folders in IDEs
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Objective-C++ is compiled as C++, OBJCXX only exists since CMake 3.16.
if(WIN32)
	enable_language(RC)
endif()

set(FREAC_VERSION  1.1)
set(FREAC_REVISION 0)

# The BoCA API version, also used in the file names of the components
set(FREAC_BOCA_VERSION 1.0)

include(cmake/Platform.cmake)
include(cmake/Options.cmake)

find_package(BoCA ${FREAC_BOCA_VERSION} REQUIRED)

include(cmake/BuildFlags.cmake)
include(cmake/Resources.cmake)

add_subdirectory(src)

include(cmake/Components.cmake)
add_subdirectory(components)

add_subdirectory(test/metadata)

include(cmake/Install.cmake)
include(cmake/MaintainerTargets.cmake)
