qt_add_executable(appMeetPlace
    main.cpp
)

set_source_files_properties(
    qml/theme/DesignTokens/Light_mode.qml
    qml/theme/DesignTokens/Dark_mode.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(appMeetPlace
    URI MeetPlace
    QML_FILES
        qml/Main.qml
        qml/screens/AuthAppWindow.qml
        qml/screens/HomeAppWindow.qml
        qml/screens/RegAppWindow.qml
        qml/screens/VideoCallScreen.qml
        qml/screens/settings/SettingsCamera.qml
        qml/screens/settings/SettingsProfile.qml
        qml/screens/settings/SettingsSound.qml
        qml/components/ControlsTextField.qml
        qml/components/MainButton_Light.qml
        qml/components/ThemeSwitch.qml
        qml/components/Icon_Settings.qml
        qml/components/Icon_Placeholder.qml
        qml/components/ControlsButton.qml
        qml/components/ControlsButtonCallBar.qml
        qml/components/Message_square.qml
        qml/components/Mic.qml
        qml/components/MicIcon.qml
        qml/components/Mic_off.qml
        qml/components/Monitor.qml
        qml/components/MonitorIcon.qml
        qml/components/Monitor_1.qml
        qml/components/PhoneOffIcon.qml
        qml/components/User_plus.qml
        qml/components/UsersIcon.qml
        qml/components/Video.qml
        qml/components/VideoIcon.qml
        qml/components/Video_off.qml
        qml/components/ParticipantCard.qml
        qml/components/ControlsSlider.qml
        qml/components/LeftNav.qml
        qml/components/Select_Field.qml
        qml/components/CameraPreview.qml
        qml/components/Edit_2.qml
        qml/components/Edit_3.qml
        qml/components/Chat.qml
        qml/components/Chat_Box.qml
        qml/components/Room_members.qml
        qml/components/MicrophoneTestButton.qml
        qml/components/Join_window.qml
        qml/theme/DesignTokens/Dark_mode.qml
        qml/theme/DesignTokens/Dark_modeColors.qml
        qml/theme/DesignTokens/Dark_modeTheme.qml
        qml/theme/DesignTokens/Light_mode.qml
        qml/theme/DesignTokens/Light_modeColors.qml
        qml/theme/DesignTokens/Light_modeTheme.qml
    RESOURCES

        # По мере создания сюда добавлются новые интерфейсы:
        # qml/screens/StartScreen.qml
        # qml/components/VideoTile.qml
        # qml/theme/Theme.qml
)

set_target_properties(appMeetPlace PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME MeetPlace
    MACOSX_BUNDLE_GUI_IDENTIFIER ru.enjine.meetplace
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE_LONG_VERSION_STRING ${PROJECT_VERSION}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

if(APPLE AND NOT IOS)
    set_target_properties(appMeetPlace PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/macos/Info.plist.in"
    )
endif()

target_link_libraries(appMeetPlace PRIVATE
    Qt6::Quick
    Qt6::VirtualKeyboard
    core
)

if (TARGET importedcontent)
    target_link_libraries(appMeetPlace PRIVATE importedcontent)
endif()

install(TARGETS appMeetPlace
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
