ckbb_add_module(MultiUserClient
    SOURCES
        MultiUserClient.cpp
        MultiuserModule.cpp
        CKMultiuserManager.cpp
        DistributedClasses.cpp
        CKMultiuserManager.h
        Behaviors/CreateSession.cpp
        Behaviors/JoinSession.cpp
        Behaviors/LeaveSession.cpp
        Behaviors/GetSessionState.cpp
        Behaviors/GetSessionsList.cpp
        Behaviors/SetUserName.cpp
        Behaviors/LockSession.cpp
        Behaviors/UnlockSession.cpp
        Behaviors/RemoveUser.cpp
        Behaviors/GetIncomingUser.cpp
        Behaviors/GetOutgoingUser.cpp
        Behaviors/UserNameModified.cpp
        Behaviors/NetworkSendMessage.cpp
        Behaviors/NetworkSendMessageToList.cpp
        Behaviors/NetworkSendArrayMessage.cpp
        Behaviors/NetworkSendArrayMessageToList.cpp
        Behaviors/NetworkWaitMessage.cpp
        Behaviors/NetworkWaitArrayMessage.cpp
        Behaviors/GetSessionTime.cpp
        Behaviors/ManageDistributedClasses.cpp
        Behaviors/DistributedObjectCreated.cpp
        Behaviors/CreateDistributedObject.cpp
        Behaviors/GetUserProperties.cpp
        Behaviors/SetUserProperties.cpp
        Behaviors/BindDistributedObject.cpp
        Behaviors/ControlDistributedObject.cpp
        Behaviors/ReleaseDistributedObject.cpp
        Behaviors/DestroyDistributedObject.cpp
        Behaviors/DistributedObjectDestroyed.cpp
        Behaviors/UserPropertyModified.cpp
        Behaviors/SetPrediction.cpp
        Behaviors/GetCurrentOwner.cpp
        Behaviors/OwnerChanged.cpp
        Behaviors/SetPredictionPeriod.cpp
)

if(TARGET VSManager2 OR TARGET VSManager2Static)
    foreach(target MultiUserClient MultiUserClientStatic)
        if(TARGET ${target})
            target_sources(${target} PRIVATE
                MultiuserConnection.h
                MultiuserConnection.cpp
                MultiuserParameters.cpp
                MultiuserSessions.cpp
                MultiuserMessages.cpp
                DistributedObjects.cpp
                Prediction.h
                Prediction.cpp
            )
            target_compile_definitions(${target} PRIVATE CKBB_VSMANAGER2 NOMINMAX)
            target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../Managers/VSManager2")
            if(target STREQUAL "MultiUserClientStatic")
                target_link_libraries(${target} PRIVATE NK2Static)
            else()
                target_link_libraries(${target} PRIVATE NK2)
            endif()
        endif()
    endforeach()
    if(TARGET VSManager2 AND TARGET MultiUserClient)
        add_dependencies(MultiUserClient VSManager2)
    endif()
endif()

if(COMMAND ckbb_tests_enabled AND TARGET CK2_3D AND TARGET MultiUserClient AND NOT CK_LIB)
    ckbb_tests_enabled(MultiUserClient _test_multiuser)
    if(_test_multiuser)
        add_executable(multiuser_declarations tests/DeclarationTests.cpp)
        target_compile_features(multiuser_declarations PRIVATE cxx_std_17)
        target_compile_definitions(multiuser_declarations PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
        target_link_libraries(multiuser_declarations PRIVATE CK2 VxMath)
        ckbb_configure_test_runtime(multiuser_declarations)
        add_dependencies(multiuser_declarations CK2_3D MultiUserClient)
        add_test(NAME multiuser_declarations COMMAND multiuser_declarations "$<TARGET_FILE:CK2_3D>"
                 MultiUserClient "$<TARGET_FILE:MultiUserClient>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/MultiUserClient.tsv")
        if(TARGET VSManager2)
            add_dependencies(multiuser_declarations VSManager2)
            add_test(NAME vsmanager2_declarations COMMAND multiuser_declarations "$<TARGET_FILE:CK2_3D>"
                     VSManager2 "$<TARGET_FILE:VSManager2>" "${CMAKE_CURRENT_SOURCE_DIR}/../../Managers/VSManager2/VSManager2.tsv")
        endif()
        if(TARGET VS2Embedded)
            add_dependencies(multiuser_declarations VS2Embedded)
            add_test(NAME vs2_embedded_declarations COMMAND multiuser_declarations "$<TARGET_FILE:CK2_3D>"
                     VS2Embedded "$<TARGET_FILE:VS2Embedded>" "${CMAKE_CURRENT_SOURCE_DIR}/../../Managers/VS2Embedded/VS2Embedded.tsv")
        endif()

        add_executable(multiuser_connection tests/ConnectionTests.cpp)
        target_compile_features(multiuser_connection PRIVATE cxx_std_17)
        target_include_directories(multiuser_connection PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        target_link_libraries(multiuser_connection PRIVATE CK2 VxMath)
        ckbb_configure_test_runtime(multiuser_connection)
        add_dependencies(multiuser_connection CK2_3D MultiUserClient)
        if(TARGET VSServer2 AND TARGET VSManager2 AND NOT CMAKE_CROSSCOMPILING)
            add_executable(MultiUserServer EXCLUDE_FROM_ALL tests/MultiUserServer.cpp)
            target_link_libraries(MultiUserServer PRIVATE VSServer2)
            set_target_properties(MultiUserServer PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

            add_executable(multiuser_prediction_math tests/PredictionTests.cpp Prediction.cpp)
            target_include_directories(multiuser_prediction_math PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
            target_link_libraries(multiuser_prediction_math PRIVATE CK2 VxMath NK2)
            ckbb_configure_test_runtime(multiuser_prediction_math)
            add_test(NAME multiuser_prediction_math COMMAND multiuser_prediction_math)

            add_executable(multiuser_network tests/NetworkTests.cpp)
            target_compile_features(multiuser_network PRIVATE cxx_std_17)
            target_include_directories(multiuser_network PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
            target_link_libraries(multiuser_network PRIVATE CK2 VxMath)
            ckbb_configure_test_runtime(multiuser_network)
            add_dependencies(multiuser_network multiuser_prediction_math MultiUserServer VS2Embedded VSManager2 CK2_3D MultiUserClient)
            if(TARGET VCrypt)
                set(vsm_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../Managers/VSManager2")
                add_executable(vsmanager2_vcrypt "${vsm_dir}/tests/VCryptTests.cpp" "${vsm_dir}/VSMConnectionManager2.cpp")
                target_include_directories(vsmanager2_vcrypt PRIVATE "${vsm_dir}")
                target_compile_definitions(vsmanager2_vcrypt PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS VSM_VCRYPT)
                target_link_libraries(vsmanager2_vcrypt PRIVATE CK2 VSServer2 VCrypt OpenSSL::Crypto)
                ckbb_configure_test_runtime(vsmanager2_vcrypt)
                add_test(NAME vsmanager2_vcrypt COMMAND vsmanager2_vcrypt)
                add_dependencies(multiuser_network vsmanager2_vcrypt)
            endif()
            add_test(NAME multiuser_embedded COMMAND multiuser_network "$<TARGET_FILE:CK2_3D>"
                     "$<TARGET_FILE:VSManager2>" "$<TARGET_FILE:MultiUserClient>" "$<TARGET_FILE:VS2Embedded>" embedded)
            find_package(Python3 COMPONENTS Interpreter QUIET)
            if(Python3_Interpreter_FOUND)
                set(loopback "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/Loopback.py"
                    "$<TARGET_FILE:MultiUserServer>" "$<TARGET_FILE:multiuser_network>"
                    "$<TARGET_FILE:CK2_3D>" "$<TARGET_FILE:VSManager2>" "$<TARGET_FILE:MultiUserClient>")
                add_test(NAME multiuser_loopback COMMAND ${loopback})
                add_test(NAME multiuser_prediction COMMAND ${loopback} predict)
                set_tests_properties(multiuser_loopback multiuser_prediction multiuser_embedded PROPERTIES TIMEOUT 45)
                find_program(OPENSSL_EXECUTABLE openssl)
                get_target_property(has_tls NK2 NK2_HAS_TLS)
                if(OPENSSL_EXECUTABLE AND has_tls)
                    add_test(NAME multiuser_tls COMMAND ${loopback} "${OPENSSL_EXECUTABLE}")
                    set_tests_properties(multiuser_tls PROPERTIES TIMEOUT 90)
                endif()
            endif()
        endif()
        add_test(NAME multiuser_connection COMMAND multiuser_connection
                "$<TARGET_FILE:CK2_3D>" "$<TARGET_FILE:MultiUserClient>")
    endif()
endif()
