set(QIZHENG_LIBLIUI_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/../../libliui"
    CACHE PATH "libliui 源码树（含 include/libliui）")
set(QIZHENG_LIBLIUI_BUILD
    "${QIZHENG_LIBLIUI_ROOT}/build"
    CACHE PATH "libliui 构建目录（含 liblibliui_*.so）")

foreach(_qizheng_libliui_lib core ui log)
    if(NOT EXISTS
       "${QIZHENG_LIBLIUI_BUILD}/liblibliui_${_qizheng_libliui_lib}.so")
        message(FATAL_ERROR
            "找不到 liblibliui_${_qizheng_libliui_lib}.so："
            "${QIZHENG_LIBLIUI_BUILD}（先构建 libliui）")
    endif()
endforeach()
foreach(_qizheng_libliui_lib agency agency_host canvas_agency)
    if(NOT EXISTS
       "${QIZHENG_LIBLIUI_BUILD}/liblibliui_${_qizheng_libliui_lib}.so")
        message(FATAL_ERROR
            "找不到 liblibliui_${_qizheng_libliui_lib}.so："
            "${QIZHENG_LIBLIUI_BUILD}（先构建 libliui）")
    endif()
endforeach()

add_library(libliui::log SHARED IMPORTED)
set_target_properties(libliui::log PROPERTIES
    IMPORTED_LOCATION "${QIZHENG_LIBLIUI_BUILD}/liblibliui_log.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include")

add_library(libliui::core SHARED IMPORTED)
set_target_properties(libliui::core PROPERTIES
    IMPORTED_LOCATION "${QIZHENG_LIBLIUI_BUILD}/liblibliui_core.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include"
    INTERFACE_LINK_LIBRARIES libliui::log)

add_library(libliui::ui SHARED IMPORTED)
set_target_properties(libliui::ui PROPERTIES
    IMPORTED_LOCATION "${QIZHENG_LIBLIUI_BUILD}/liblibliui_ui.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include"
    INTERFACE_LINK_LIBRARIES libliui::core)

add_library(libliui::agency SHARED IMPORTED)
set_target_properties(libliui::agency PROPERTIES
    IMPORTED_LOCATION "${QIZHENG_LIBLIUI_BUILD}/liblibliui_agency.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include")

add_library(libliui::agency_host SHARED IMPORTED)
set_target_properties(libliui::agency_host PROPERTIES
    IMPORTED_LOCATION
        "${QIZHENG_LIBLIUI_BUILD}/liblibliui_agency_host.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include"
    INTERFACE_LINK_LIBRARIES libliui::agency)

add_library(libliui::canvas_agency SHARED IMPORTED)
set_target_properties(libliui::canvas_agency PROPERTIES
    IMPORTED_LOCATION
        "${QIZHENG_LIBLIUI_BUILD}/liblibliui_canvas_agency.so"
    INTERFACE_INCLUDE_DIRECTORIES "${QIZHENG_LIBLIUI_ROOT}/include"
    INTERFACE_LINK_LIBRARIES "libliui::agency;libliui::core")

set(CMAKE_BUILD_RPATH "${QIZHENG_LIBLIUI_BUILD}")

find_package(PNG REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(XKBCOMMON REQUIRED IMPORTED_TARGET xkbcommon)

add_library(qizheng_app_view STATIC
    src/view_model.cpp
    src/interaction.cpp
    src/time_input.cpp
    src/scene.cpp
    src/shell.cpp
    src/paint.cpp
    src/chart_input.cpp
    src/page.cpp
    src/western_view_model.cpp
    src/western_page.cpp
    src/transit_search.cpp
    src/wheel.cpp)
target_compile_features(qizheng_app_view PUBLIC cxx_std_26)
target_include_directories(qizheng_app_view PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(qizheng_app_view PUBLIC
    Qizheng::Full
    libliui::ui
    libliui::core)

add_executable(qizheng_app
    src/main.cpp
    src/lap_frame.cpp
    src/lap_input.cpp)
target_compile_features(qizheng_app PRIVATE cxx_std_26)
target_compile_definitions(qizheng_app PRIVATE
    "QIZHENG_DEFAULT_EPHEMERIS=\"${CMAKE_SOURCE_DIR}/data/de440s.bsp\"")
target_link_libraries(qizheng_app PRIVATE
    qizheng_app_view
    Qizheng::Full
    libliui::ui
    libliui::core
    libliui::agency
    libliui::agency_host
    libliui::canvas_agency
    nlohmann_json::nlohmann_json
    PkgConfig::XKBCOMMON
    PNG::PNG
    Threads::Threads)
set_target_properties(qizheng_app PROPERTIES
    BUILD_RPATH "${QIZHENG_LIBLIUI_BUILD}")

if(BUILD_TESTING)
    add_executable(qizheng_app_test tests/app_test.cpp)
    target_compile_features(qizheng_app_test PRIVATE cxx_std_26)
    target_link_libraries(qizheng_app_test PRIVATE
        qizheng_app_view
        Qizheng::Full
        libliui::ui
        libliui::core)
    add_test(NAME qizheng.app COMMAND qizheng_app_test)
    set_target_properties(qizheng_app_test PROPERTIES
        BUILD_RPATH "${QIZHENG_LIBLIUI_BUILD}")
endif()
