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
