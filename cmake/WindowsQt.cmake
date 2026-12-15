# Prebuilt Qt 6.8.3 for Visual Studio 2022 x64.
set(qt_repo "https://download.qt.io/online/qtsdkrepository/windows_x86/desktop/qt6_683/qt6_683")
set(qt_build "6.8.3-0-202503201308")
set(qt_platform "Windows-Windows_11_23H2-MSVC2022-Windows-Windows_11_23H2-X86_64.7z")

FetchContent_Declare(qtbase
    URL "${qt_repo}/qt.qt6.683.win64_msvc2022_64/${qt_build}qtbase-${qt_platform}"
    URL_HASH SHA256=41688269fac0565db956c66d9eecae777d16197e0c02cd81b88640c1f5d73d3f)
FetchContent_Declare(qtimageformats
    URL "${qt_repo}/qt.qt6.683.addons.qtimageformats.win64_msvc2022_64/${qt_build}qtimageformats-${qt_platform}"
    URL_HASH SHA256=55f4d6aeb3270da0d3f88318e704aadf73dbd4c64b6dd17811cc5988062a5cd0)
FetchContent_MakeAvailable(qtbase qtimageformats)

set(Qt6_DIR "${qtbase_SOURCE_DIR}/lib/cmake/Qt6")
find_package(Qt6 6.8.3 EXACT REQUIRED COMPONENTS Widgets)
set(Qt6QWebpPlugin_DIR "${qtimageformats_SOURCE_DIR}/lib/cmake/Qt6Gui")
find_package(Qt6QWebpPlugin CONFIG REQUIRED)


set(app_dir "$<TARGET_FILE_DIR:car_gui>")
add_custom_target(qt_runtime
    COMMAND ${CMAKE_COMMAND} -E make_directory "${app_dir}/platforms" "${app_dir}/imageformats"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::Core>" "$<TARGET_FILE:Qt6::Gui>" "$<TARGET_FILE:Qt6::Widgets>" "${app_dir}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::QWindowsIntegrationPlugin>" "${app_dir}/platforms"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<TARGET_FILE:Qt6::QJpegPlugin>" "$<TARGET_FILE:Qt6::QWebpPlugin>" "${app_dir}/imageformats"
    VERBATIM)
