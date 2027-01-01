cmake_minimum_required(VERSION 3.21)

project(megabox-studio VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.10 REQUIRED COMPONENTS Network SerialPort Svg Widgets)
qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(megabox-studio
    main.cpp
    device/BoxScreen.h
    device/BoxSettings.h
    device/Device.cpp
    device/Device.h
    device/TransferStatus.h
    platform/MediaMonitor.h
    platform/MediaMonitorWindows.cpp
    platform/NotificationMonitor.h
    platform/NotificationMonitorWindows.cpp
    platform/PingMonitor.cpp
    platform/PingMonitor.h
    platform/RunningApps.h
    platform/RunningAppsWindows.cpp
    platform/SystemActions.h
    platform/SystemActionsWindows.cpp
    platform/SystemStats.h
    platform/SystemStatsCpu.cpp
    platform/SystemStatsNvidia.cpp
    platform/SystemStatsWindows.cpp
    platform/SystemVolume.h
    platform/SystemVolumeWindows.cpp
    platform/WindowsRuntime.h
    protocol/Frame.cpp
    protocol/Frame.h
    protocol/ProtocolString.cpp
    protocol/ProtocolString.h
    protocol/ScreenImage.cpp
    protocol/ScreenImage.h
    services/AudioService.cpp
    services/AudioService.h
    services/LogService.cpp
    services/LogService.h
    services/MacroAction.h
    services/MacroIcon.cpp
    services/MacroIcon.h
    services/MacroLayout.cpp
    services/MacroLayout.h
    services/MacroProfiles.cpp
    services/MacroProfiles.h
    services/MacroService.cpp
    services/MacroService.h
    services/MediaService.cpp
    services/MediaService.h
    services/NotificationService.cpp
    services/NotificationService.h
    services/NotificationSettings.cpp
    services/NotificationSettings.h
    services/PcStatsService.cpp
    services/PcStatsService.h
    services/PcStatsSettings.cpp
    services/PcStatsSettings.h
    services/TimeService.cpp
    services/TimeService.h
    services/TransferService.cpp
    services/TransferService.h
    services/WeatherService.cpp
    services/WeatherService.h
    services/WeatherSettings.cpp
    services/WeatherSettings.h
    ui/FramelessWindow.cpp
    ui/FramelessWindow.h
    ui/MainWindow.cpp
    ui/MainWindow.h
    ui/Sidebar.cpp
    ui/Sidebar.h
    ui/Theme.cpp
    ui/Theme.h
    ui/TitleBar.cpp
    ui/TitleBar.h
    ui/pages/HomePage.cpp
    ui/pages/HomePage.h
    ui/pages/MacroPage.cpp
    ui/pages/MacroPage.h
    ui/pages/MonitorPage.cpp
    ui/pages/MonitorPage.h
    ui/pages/NotificationPage.cpp
    ui/pages/NotificationPage.h
    ui/pages/OverviewPage.cpp
    ui/pages/OverviewPage.h
    ui/pages/Page.cpp
    ui/pages/Page.h
    ui/pages/SettingsPage.cpp
    ui/pages/SettingsPage.h
    ui/widgets/ApplyBar.cpp
    ui/widgets/ApplyBar.h
    ui/widgets/BoxPreview.cpp
    ui/widgets/BoxPreview.h
    ui/widgets/Button.cpp
    ui/widgets/Button.h
    ui/widgets/CaptionButton.cpp
    ui/widgets/CaptionButton.h
    ui/widgets/Card.cpp
    ui/widgets/Card.h
    ui/widgets/CheckBox.cpp
    ui/widgets/CheckBox.h
    ui/widgets/CityField.cpp
    ui/widgets/CityField.h
    ui/widgets/ComboBox.cpp
    ui/widgets/ComboBox.h
    ui/widgets/ConfirmDialog.cpp
    ui/widgets/ConfirmDialog.h
    ui/widgets/ConnectionGuide.cpp
    ui/widgets/ConnectionGuide.h
    ui/widgets/ConnectionStatus.cpp
    ui/widgets/ConnectionStatus.h
    ui/widgets/Divider.cpp
    ui/widgets/Divider.h
    ui/widgets/FocusOutline.cpp
    ui/widgets/FocusOutline.h
    ui/widgets/IconBadge.cpp
    ui/widgets/IconBadge.h
    ui/widgets/IconButton.cpp
    ui/widgets/IconButton.h
    ui/widgets/IconDialog.cpp
    ui/widgets/IconDialog.h
    ui/widgets/IconLabel.cpp
    ui/widgets/IconLabel.h
    ui/widgets/IconPicker.cpp
    ui/widgets/IconPicker.h
    ui/widgets/LetterBadge.cpp
    ui/widgets/LetterBadge.h
    ui/widgets/LinkButton.cpp
    ui/widgets/LinkButton.h
    ui/widgets/LogView.cpp
    ui/widgets/LogView.h
    ui/widgets/MacroButton.cpp
    ui/widgets/MacroButton.h
    ui/widgets/MacroEditor.cpp
    ui/widgets/MacroEditor.h
    ui/widgets/MacroGrid.cpp
    ui/widgets/MacroGrid.h
    ui/widgets/MacroPanel.cpp
    ui/widgets/MacroPanel.h
    ui/widgets/MacroTile.cpp
    ui/widgets/MacroTile.h
    ui/widgets/NavButton.cpp
    ui/widgets/NavButton.h
    ui/widgets/Overlay.cpp
    ui/widgets/Overlay.h
    ui/widgets/PercentLabel.cpp
    ui/widgets/PercentLabel.h
    ui/widgets/ProfileDialog.cpp
    ui/widgets/ProfileDialog.h
    ui/widgets/SegmentedControl.cpp
    ui/widgets/SegmentedControl.h
    ui/widgets/ShortcutField.cpp
    ui/widgets/ShortcutField.h
    ui/widgets/Slider.cpp
    ui/widgets/Slider.h
    ui/widgets/StatusDot.cpp
    ui/widgets/StatusDot.h
    ui/widgets/StatusLabel.cpp
    ui/widgets/StatusLabel.h
    ui/widgets/Switch.cpp
    ui/widgets/Switch.h
    ui/widgets/TextArea.cpp
    ui/widgets/TextArea.h
    ui/widgets/TextField.cpp
    ui/widgets/TextField.h
    ui/widgets/TextLabel.cpp
    ui/widgets/TextLabel.h
    ui/widgets/TimeField.cpp
    ui/widgets/TimeField.h
)

# Dùng chung file font với firmware
set(MANROPE_FONT ../firmware/main/ui/fonts/Manrope.ttf)
set_source_files_properties(${MANROPE_FONT} PROPERTIES QT_RESOURCE_ALIAS Manrope.ttf)
qt_add_resources(megabox-studio fonts PREFIX /fonts FILES ${MANROPE_FONT})
qt_add_resources(megabox-studio code_font PREFIX /fonts BASE assets/fonts FILES
    assets/fonts/JetBrainsMono-Medium.ttf
)

qt_add_resources(megabox-studio icons PREFIX /icons BASE assets/icons FILES
    assets/icons/chevron_down.svg
    assets/icons/copy.svg
    assets/icons/delete.svg
    assets/icons/download.svg
    assets/icons/macro_add.svg
    assets/icons/macro_app.svg
    assets/icons/macro_browser.svg
    assets/icons/macro_build.svg
    assets/icons/macro_camera.svg
    assets/icons/macro_chat.svg
    assets/icons/macro_folder.svg
    assets/icons/macro_git.svg
    assets/icons/macro_leave.svg
    assets/icons/macro_lock.svg
    assets/icons/macro_mic_off.svg
    assets/icons/macro_play.svg
    assets/icons/macro_record.svg
    assets/icons/macro_screenshot.svg
    assets/icons/macro_shortcut.svg
    assets/icons/macro_sleep.svg
    assets/icons/macro_terminal.svg
    assets/icons/macro_text.svg
    assets/icons/monitor_cpu.svg
    assets/icons/monitor_gpu.svg
    assets/icons/monitor_memory.svg
    assets/icons/monitor_network.svg
    assets/icons/nav_audio.svg
    assets/icons/nav_home.svg
    assets/icons/nav_macro.svg
    assets/icons/nav_monitor.svg
    assets/icons/nav_notifications.svg
    assets/icons/nav_overview.svg
    assets/icons/nav_power.svg
    assets/icons/nav_settings.svg
    assets/icons/pause.svg
    assets/icons/play.svg
    assets/icons/settings_connection.svg
    assets/icons/settings_display.svg
    assets/icons/settings_sound.svg
    assets/icons/status_connected.svg
    assets/icons/status_connecting.svg
    assets/icons/status_disconnected.svg
    assets/icons/status_error.svg
    assets/icons/status_updating.svg
    assets/icons/upload.svg
    assets/icons/usb.svg
    assets/icons/window_close.svg
    assets/icons/window_minimize.svg
)

target_compile_definitions(megabox-studio PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_compile_options(megabox-studio PRIVATE -Wall -Wextra)
target_link_libraries(megabox-studio PRIVATE
    Qt6::Network
    Qt6::SerialPort
    Qt6::Svg
    Qt6::Widgets
    dwmapi
    iphlpapi
    pdh
    runtimeobject
    shcore
    wtsapi32
)

# Bản Debug giữ cửa sổ console để xem log
set_target_properties(megabox-studio PROPERTIES
    WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>
)

# Chạy app với PATH đã trỏ tới DLL của Qt (đặt trong preset).
add_custom_target(run
    COMMAND megabox-studio
    DEPENDS megabox-studio
    USES_TERMINAL
)
