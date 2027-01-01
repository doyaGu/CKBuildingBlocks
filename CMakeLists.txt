# =============================================================================
# CKBuildingBlocks - Virtools Building Blocks Collection
# =============================================================================
cmake_minimum_required(VERSION 3.25)

project(CKBuildingBlocks
        VERSION 2.1.0.14
        DESCRIPTION "Virtools Building Blocks Collection"
        LANGUAGES C CXX
)

# =============================================================================
# Determine if top-level project
# =============================================================================
if (CMAKE_VERSION VERSION_GREATER_EQUAL "3.21")
    if (PROJECT_IS_TOP_LEVEL)
        set(CKBB_IS_TOP_LEVEL ON)
    else ()
        set(CKBB_IS_TOP_LEVEL OFF)
    endif ()
else ()
    if (CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
        set(CKBB_IS_TOP_LEVEL ON)
    else ()
        set(CKBB_IS_TOP_LEVEL OFF)
    endif ()
endif ()

# =============================================================================
# Platform and build checks
# =============================================================================
if (CKBB_IS_TOP_LEVEL AND CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds not allowed. Run CMake from a separate directory: cmake -B build")
endif ()

# =============================================================================
# C++ standard
# =============================================================================
if (NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 98)
endif ()
if (NOT DEFINED CMAKE_CXX_STANDARD_REQUIRED)
    set(CMAKE_CXX_STANDARD_REQUIRED NO)
endif ()
if (NOT DEFINED CMAKE_CXX_EXTENSIONS)
    set(CMAKE_CXX_EXTENSIONS YES)
endif ()

# =============================================================================
# Project options
# =============================================================================
option(CKBB_BUILD_ALL_MODULES "Build all available building block modules" ON)
option(CKBB_BUILD_SHARED "Build building blocks as DLLs (SHARED)" ON)
option(CKBB_BUILD_STATIC "Build building blocks as static libraries (STATIC)" OFF)
option(CKBB_INSTALL "Generate install target" ${CKBB_IS_TOP_LEVEL})
option(CKBB_BUILD_TESTS "Build the test suite" ${CKBB_IS_TOP_LEVEL})
include(cmake/CKBBModule.cmake)

# =============================================================================
# CMake modules
# =============================================================================
include(GNUInstallDirs)

# =============================================================================
# Top-level project settings
# =============================================================================
if (CKBB_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
    set_property(GLOBAL PROPERTY PREDEFINED_TARGETS_FOLDER "CMakeTargets")
    set(CMAKE_USE_RELATIVE_PATHS TRUE)

    get_property(IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if (NOT IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
        message(STATUS "[CKBuildingBlocks] Setting build type to 'Release'")
        set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the build type" FORCE)
        set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
    endif ()

    if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
        set(CMAKE_INSTALL_PREFIX "${PROJECT_SOURCE_DIR}/install" CACHE PATH "Installation directory" FORCE)
        message(STATUS "[CKBuildingBlocks] Setting install directory to ${CMAKE_INSTALL_PREFIX}")
    endif ()

    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif ()

# =============================================================================
# Compiler settings
# =============================================================================
if (MSVC)
    add_compile_definitions(
            _CRT_SECURE_NO_WARNINGS
            _CRT_NONSTDC_NO_WARNINGS
)
endif ()

# =============================================================================
# Virtools SDK
# =============================================================================
if (NOT TARGET VxMath AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../VxMath/CMakeLists.txt")
    if (CKBB_BUILD_STATIC AND NOT CKBB_BUILD_SHARED)
        set(VXMATH_BUILD_SHARED OFF CACHE BOOL "" FORCE)
        set(VXMATH_BUILD_STATIC ON CACHE BOOL "" FORCE)
    endif ()
    if (CKBB_INSTALL)
        set(VXMATH_INSTALL ON CACHE BOOL "Generate install target" FORCE)
    endif ()
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../VxMath" "${CMAKE_CURRENT_BINARY_DIR}/VxMath")
endif ()

if (NOT TARGET CK2 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../CK2/CMakeLists.txt")
    if (CKBB_BUILD_STATIC AND NOT CKBB_BUILD_SHARED)
        set(CK2_BUILD_SHARED OFF CACHE BOOL "" FORCE)
        set(CK2_BUILD_STATIC ON CACHE BOOL "" FORCE)
    endif ()
    if (CKBB_INSTALL)
        set(CK2_INSTALL ON CACHE BOOL "Generate install target" FORCE)
    endif ()
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../CK2" "${CMAKE_CURRENT_BINARY_DIR}/CK2")
endif ()

if (NOT TARGET VxMath OR NOT TARGET CK2)
    set(VIRTOOLS_SDK_PATH "" CACHE PATH "Path to the Virtools SDK")
    option(VIRTOOLS_SDK_FETCH_FROM_GIT "Fetch Virtools SDK from git if not found" OFF)
    set(VIRTOOLS_SDK_FETCH_FROM_GIT_PATH "" CACHE FILEPATH "Location to download SDK")

    if (NOT VIRTOOLS_SDK_PATH)
        if (DEFINED ENV{VIRTOOLS_SDK_PATH})
            set(VIRTOOLS_SDK_PATH "$ENV{VIRTOOLS_SDK_PATH}" CACHE PATH "Path to the Virtools SDK" FORCE)
        elseif (DEFINED ENV{VIRTOOLS_SDK})
            set(VIRTOOLS_SDK_PATH "$ENV{VIRTOOLS_SDK}" CACHE PATH "Path to the Virtools SDK" FORCE)
        endif ()
    endif ()

    if (NOT VIRTOOLS_SDK_PATH)
        if (VIRTOOLS_SDK_FETCH_FROM_GIT)
            include(FetchContent)
            set(FETCHCONTENT_BASE_DIR_SAVE ${FETCHCONTENT_BASE_DIR})
            if (VIRTOOLS_SDK_FETCH_FROM_GIT_PATH)
                get_filename_component(FETCHCONTENT_BASE_DIR "${VIRTOOLS_SDK_FETCH_FROM_GIT_PATH}" REALPATH BASE_DIR "${CMAKE_SOURCE_DIR}")
            endif ()
            FetchContent_Declare(
                    virtools_sdk
                    GIT_REPOSITORY https://github.com/doyaGu/Virtools-SDK-2.1.git
                    GIT_TAG 3f4377c5937c77f60ea0eed5f9ef9ea3f784317c
)
            message(STATUS "[CKBuildingBlocks] Downloading Virtools SDK")
            FetchContent_MakeAvailable(virtools_sdk)
            set(VIRTOOLS_SDK_PATH "${virtools_sdk_SOURCE_DIR}" CACHE PATH "Path to the Virtools SDK" FORCE)
            set(FETCHCONTENT_BASE_DIR ${FETCHCONTENT_BASE_DIR_SAVE})
        else ()
            message(FATAL_ERROR "Virtools SDK location was not specified. Please set VIRTOOLS_SDK_PATH or enable VIRTOOLS_SDK_FETCH_FROM_GIT.")
        endif ()
    endif ()

    find_path(VIRTOOLS_SDK_INCLUDE_DIR CKAll.h
            HINTS $ENV{VIRTOOLS_SDK_PATH} ${VIRTOOLS_SDK_PATH}
            PATH_SUFFIXES Include Includes include includes
)
    if (NOT VIRTOOLS_SDK_INCLUDE_DIR)
        message(FATAL_ERROR "Virtools SDK headers not found. Expected CKAll.h under ${VIRTOOLS_SDK_PATH}.")
    endif ()

    foreach (_lib IN ITEMS CK2 VxMath)
        find_library(VIRTOOLS_SDK_${_lib}_LIB NAMES ${_lib}
                HINTS $ENV{VIRTOOLS_SDK_PATH} ${VIRTOOLS_SDK_PATH}
                PATH_SUFFIXES Lib lib
)
        if (NOT VIRTOOLS_SDK_${_lib}_LIB)
            message(FATAL_ERROR "Virtools SDK library '${_lib}' not found under ${VIRTOOLS_SDK_PATH}.")
        endif ()

        if (NOT TARGET ${_lib})
            add_library(${_lib} UNKNOWN IMPORTED)
            set_target_properties(${_lib} PROPERTIES
                    IMPORTED_LOCATION "${VIRTOOLS_SDK_${_lib}_LIB}"
                    INTERFACE_INCLUDE_DIRECTORIES "${VIRTOOLS_SDK_INCLUDE_DIR}"
)
        endif ()
    endforeach ()
endif ()

# =============================================================================
# Define all available modules
# =============================================================================
set(CKBB_ALL_MODULES
        3DTrans
        BuildingBlocksAddons1
        Cameras
        Characters
        Collision
        Controllers
        Grids
        Interface
        Lights
        Logics
        Materials-Textures
        MeshModifiers
        MidiManager
        MultiUserClient
        Narratives
        ParticleSystems
        Physics
        Sounds
        Visuals
        WorldEnvironment

        # Custom building blocks
)

foreach (_test_module IN LISTS CKBB_TEST_MODULES)
    if (NOT _test_module IN_LIST CKBB_ALL_MODULES)
        message(FATAL_ERROR "Unknown CKBB_TEST_MODULES entry: ${_test_module}")
    endif ()
endforeach ()

if (NOT WIN32)
    list(REMOVE_ITEM CKBB_ALL_MODULES
            MidiManager
)
endif ()

# Create individual options for each module
if (NOT CKBB_BUILD_ALL_MODULES)
    foreach (MODULE IN LISTS CKBB_ALL_MODULES)
        option(CKBB_BUILD_${MODULE} "Build ${MODULE} module" OFF)
    endforeach ()
endif ()

# =============================================================================
# Add subdirectories for enabled modules
# =============================================================================
set(CKBB_BUILT_MODULES "")

foreach (MODULE IN LISTS CKBB_ALL_MODULES)
    if (MODULE IN_LIST CKBB_EXCLUDED_MODULES)
        continue()
    endif ()
    set(BUILD_THIS_MODULE OFF)

    if (CKBB_BUILD_ALL_MODULES)
        set(BUILD_THIS_MODULE ON)
    elseif (CKBB_BUILD_${MODULE})
        set(BUILD_THIS_MODULE ON)
    endif ()

    if (BUILD_THIS_MODULE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${MODULE}/CMakeLists.txt")
        add_subdirectory(${MODULE})
        list(APPEND CKBB_BUILT_MODULES ${MODULE})
    endif ()
endforeach ()

# =============================================================================
# Configuration summary
# =============================================================================
if (CKBB_IS_TOP_LEVEL)
    message(STATUS "")
    message(STATUS "============================================================")
    message(STATUS "CKBuildingBlocks Configuration Summary")
    message(STATUS "============================================================")
    message(STATUS "  Version:              ${PROJECT_VERSION}")
    message(STATUS "  Build Type:           ${CMAKE_BUILD_TYPE}")
    if (VIRTOOLS_SDK_PATH)
        message(STATUS "  Virtools SDK:         ${VIRTOOLS_SDK_PATH}")
    endif ()
    message(STATUS "  Build All Modules:    ${CKBB_BUILD_ALL_MODULES}")
    message(STATUS "  Build Shared:         ${CKBB_BUILD_SHARED}")
    message(STATUS "  Build Static:         ${CKBB_BUILD_STATIC}")
    message(STATUS "  Built Modules:        ${CKBB_BUILT_MODULES}")
    message(STATUS "  Install:              ${CKBB_INSTALL}")
    message(STATUS "  Install Prefix:       ${CMAKE_INSTALL_PREFIX}")
    message(STATUS "============================================================")
    message(STATUS "")
endif ()
