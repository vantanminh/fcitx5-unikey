set(UNIKEY_CENTER_SRCS
    main.cpp
    mainwindow.cpp
)

add_executable(unikey-center ${UNIKEY_CENTER_SRCS})
set_target_properties(unikey-center PROPERTIES
    AUTOMOC TRUE
    AUTOUIC TRUE
)
target_link_libraries(unikey-center
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
    Qt${QT_MAJOR_VERSION}::Network
    unikey-lib
)
target_compile_definitions(unikey-center PRIVATE UNIKEY_CENTER_VERSION="${PROJECT_VERSION}")
target_include_directories(unikey-center PRIVATE ${CMAKE_SOURCE_DIR}/unikey)
install(TARGETS unikey-center DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES unikey-center.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
