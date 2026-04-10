cmake_minimum_required(VERSION 3.19)

# Define the project name once
project(QPPP-6.11v001 LANGUAGES CXX)

# Use the project name as a variable for the executable target
set(MY_TARGET_NAME ${PROJECT_NAME})

# Set Qt install path
if(WIN32)
    # Note: Usually better to point to the root of the kit (mingw_64)
    set(CMAKE_PREFIX_PATH "D:/Qt/6.11.0/mingw_64")
elseif(APPLE)
    set(CMAKE_PREFIX_PATH "/Users/aldosachs/Qt/6.11.0/macos")
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Widgets Multimedia MultimediaWidgets)

qt_standard_project_setup()

# Create the executable using the variable
qt_add_executable(${MY_TARGET_NAME}
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp mainwindow.h
    imagewindow.cpp imagewindow.h
    playlistwidget.cpp playlistwidget.h
    utils.h
    videowindow.cpp videowindow.h
    screenlayoutmanager.cpp screenlayoutmanager.h
)

# Link using the same variable
target_link_libraries(${MY_TARGET_NAME}
    PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Multimedia
    Qt6::MultimediaWidgets
)

include(GNUInstallDirs)

install(TARGETS ${MY_TARGET_NAME}
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ${MY_TARGET_NAME}
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
