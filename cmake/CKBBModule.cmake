include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/CKBBTests.cmake")

function(ckbb_configure_version_resource OUT_VAR TARGET_NAME FILE_DESCRIPTION ORIGINAL_FILENAME)
    if (NOT CKBB_VERSION_OVERRIDE MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+$")
        message(FATAL_ERROR "CKBB_VERSION_OVERRIDE must be a numeric four-part version")
    endif ()

    string(REPLACE "." ";" _ckbb_version_parts "${CKBB_VERSION_OVERRIDE}")
    list(GET _ckbb_version_parts 0 CKBB_RC_VERSION_MAJOR)
    list(GET _ckbb_version_parts 1 CKBB_RC_VERSION_MINOR)
    list(GET _ckbb_version_parts 2 CKBB_RC_VERSION_PATCH)
    list(GET _ckbb_version_parts 3 CKBB_RC_VERSION_TWEAK)

    set(CKBB_RC_VERSION_STRING "${CKBB_VERSION_OVERRIDE}")
    set(CKBB_RC_TARGET "${TARGET_NAME}")
    set(CKBB_RC_DESCRIPTION "${FILE_DESCRIPTION}")
    set(CKBB_RC_ORIGINAL_FILENAME "${ORIGINAL_FILENAME}")
    set(_ckbb_version_resource "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}Version.generated.rc")

    configure_file(
            "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../Version.rc.in"
            "${_ckbb_version_resource}"
            @ONLY
    )

    set(${OUT_VAR} "${_ckbb_version_resource}" PARENT_SCOPE)
endfunction()

function(ckbb_add_module TARGET_NAME)
    cmake_parse_arguments(MODULE "" "OUTPUT_NAME" "SOURCES;LINKS" ${ARGN})

    if (CKBB_BUILD_SHARED)
        set(_module_sources ${MODULE_SOURCES})
        set(_module_output_name "${TARGET_NAME}")
        if (MODULE_OUTPUT_NAME)
            set(_module_output_name "${MODULE_OUTPUT_NAME}")
        endif ()
        if (DEFINED CKBB_VERSION_OVERRIDE)
            list(FILTER _module_sources EXCLUDE REGEX "\\.rc$")
            if (WIN32)
                ckbb_configure_version_resource(
                        _module_version_resource
                        ${_module_output_name}
                        "${_module_output_name} Building Block"
                        "${_module_output_name}.dll"
                )
                list(APPEND _module_sources "${_module_version_resource}")
            endif ()
        endif ()

        add_library(${TARGET_NAME} SHARED ${_module_sources})
        target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_features(${TARGET_NAME} PRIVATE cxx_std_11)
        set_target_properties(${TARGET_NAME} PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
        target_link_libraries(${TARGET_NAME} PRIVATE CK2 VxMath ${MODULE_LINKS})
        set_target_properties(${TARGET_NAME} PROPERTIES
                RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
                LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
                ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        )

        if (MODULE_OUTPUT_NAME)
            set_target_properties(${TARGET_NAME} PROPERTIES OUTPUT_NAME "${MODULE_OUTPUT_NAME}")
        endif ()

        if (CKBB_INSTALL)
            install(TARGETS ${TARGET_NAME}
                    RUNTIME DESTINATION BuildingBlocks COMPONENT Runtime
                    LIBRARY DESTINATION BuildingBlocks COMPONENT Runtime
            )
        endif ()
    endif ()

    if (CKBB_BUILD_STATIC)
        # Static libraries should not compile Windows resources (.rc).
        set(CKBB_STATIC_SOURCES ${MODULE_SOURCES})
        list(FILTER CKBB_STATIC_SOURCES EXCLUDE REGEX "\\.rc$")

        add_library(${TARGET_NAME}Static STATIC ${CKBB_STATIC_SOURCES})
        target_include_directories(${TARGET_NAME}Static PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_compile_features(${TARGET_NAME}Static PRIVATE cxx_std_11)
        set_target_properties(${TARGET_NAME}Static PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)

        # Prefer static deps if available.
        set(_ck2_dep CK2)
        if (TARGET CK2Static)
            set(_ck2_dep CK2Static)
        endif ()
        set(_vxmath_dep VxMath)
        if (TARGET VxMathStatic)
            set(_vxmath_dep VxMathStatic)
        endif ()

        target_link_libraries(${TARGET_NAME}Static PRIVATE ${_ck2_dep} ${_vxmath_dep} ${MODULE_LINKS})
        set_target_properties(${TARGET_NAME}Static PROPERTIES
                ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
                POSITION_INDEPENDENT_CODE ON
        )

        if (MODULE_OUTPUT_NAME)
            # Avoid name collision with the DLL import library.
            set_target_properties(${TARGET_NAME}Static PROPERTIES OUTPUT_NAME "${MODULE_OUTPUT_NAME}Static")
        endif ()

        if (CKBB_INSTALL)
            install(TARGETS ${TARGET_NAME}Static
                    ARCHIVE DESTINATION lib COMPONENT Development
            )
        endif ()
    endif ()
endfunction()
