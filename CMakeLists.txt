cmake_minimum_required(VERSION 3.19)
project(QPlayerV010 LANGUAGES CXX)

# Set Qt install path if needed (Windows/macOS)
if(WIN32)
    set(CMAKE_PREFIX_PATH "D:/Qt/6.10.0/mingw_64/lib/cmake")
elseif(APPLE)
    set(CMAKE_PREFIX_PATH "/Users/aldosachs/Qt/6.10.0/macos/lib/cmake")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets Multimedia MultimediaWidgets)

qt_standard_project_setup()

qt_add_executable(QPlayerV010
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp mainwindow.h
    imagewindow.cpp imagewindow.h
    playlistwidget.cpp playlistwidget.h
    utils.h
    videowindow.cpp videowindow.h
    screenlayoutmanager.cpp screenlayoutmanager.h
    preferencesdialog.cpp preferencesdialog.h
)

target_link_libraries(QPlayerV010
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Multimedia
        Qt6::MultimediaWidgets
)

include(GNUInstallDirs)

install(TARGETS QPlayerV010
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# macOS deploy script (optional, harmless on Windows)
qt_generate_deploy_app_script(
    TARGET QPlayerV010
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
