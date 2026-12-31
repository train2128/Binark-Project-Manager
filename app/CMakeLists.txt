find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2 QuickDialogs2 Svg Widgets Network)
qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

file(GLOB_RECURSE QML_FILES RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS ui/*.qml)
foreach(f ${QML_FILES})
    get_filename_component(name ${f} NAME)
    set_source_files_properties(${f} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(ui/Theme.qml ui/Ui.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_library(binarkclient STATIC)
qt_add_qml_module(binarkclient
    URI Binark
    VERSION 1.0
    SOURCES
        src/workspace.h src/workspace.cpp src/recordmodel.h src/recordmodel.cpp src/platform.h src/platform.cpp
        src/mirror.h src/mirror.cpp src/visuals.h src/visuals.cpp
        src/application.h src/application.cpp src/canvas.h src/canvas.cpp src/handwriting.h src/handwriting.cpp
        src/sketch.h src/sketch.cpp
    QML_FILES ${QML_FILES})
qt_add_resources(THEME theme/theme.qrc) # colours, sizes, fonts, logos and icons
target_sources(binarkclient PRIVATE ${THEME})
target_include_directories(binarkclient PUBLIC src)
target_link_libraries(binarkclient PUBLIC binarkcore Qt6::Quick Qt6::QuickControls2 Qt6::QuickDialogs2 Qt6::Svg Qt6::Widgets Qt6::Network) # Network: QLocalSocket, so only one Binark runs
if(WIN32)
    target_link_libraries(binarkclient PUBLIC ole32 oleaut32) # the Windows handwriting recognizer
endif()

qt_add_executable(binark WIN32 src/main.cpp)
target_link_libraries(binark PRIVATE binarkclient binarkclientplugin)
set_target_properties(binark PROPERTIES OUTPUT_NAME binark-project-manager INSTALL_RPATH "$ORIGIN/../lib") # for packages that bring their own Qt
if(WIN32)
    target_sources(binark PRIVATE binark.rc)
    target_include_directories(binark PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}) # windres looks for the icon here
    target_link_libraries(binark PRIVATE user32)
endif()
install(TARGETS binark COMPONENT client)
