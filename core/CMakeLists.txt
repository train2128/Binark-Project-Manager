find_package(Qt6 6.8 REQUIRED COMPONENTS Core Sql)
add_library(binarkcore STATIC
    record.h record.cpp
    queries.h queries.cpp
    store.h store.cpp
    commands.h commands.cpp
    capture.h capture.cpp
    markdown.h markdown.cpp
    strokes.h strokes.cpp
    shapes.h shapes.cpp canvaspage.h canvaspage.cpp)
target_include_directories(binarkcore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(binarkcore PUBLIC Qt6::Core Qt6::Sql)
