add_executable(qizheng_smoke_test smoke.cpp)
target_link_libraries(qizheng_smoke_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.smoke COMMAND qizheng_smoke_test)

add_executable(qizheng_jpl_test jpl_test.cpp)
target_link_libraries(qizheng_jpl_test PRIVATE Qizheng::Ephemeris)
target_compile_definitions(qizheng_jpl_test PRIVATE
    QIZHENG_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME qizheng.jpl COMMAND qizheng_jpl_test)
set_tests_properties(qizheng.jpl PROPERTIES SKIP_RETURN_CODE 77)

add_executable(qizheng_time_test time_test.cpp)
target_link_libraries(qizheng_time_test PRIVATE Qizheng::Ephemeris)
add_test(NAME qizheng.time COMMAND qizheng_time_test)

add_executable(qizheng_mansion_test mansion_test.cpp)
target_link_libraries(qizheng_mansion_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.mansion COMMAND qizheng_mansion_test)

add_executable(qizheng_mansion_star_test mansion_star_test.cpp)
target_link_libraries(qizheng_mansion_star_test PRIVATE Qizheng::Ephemeris)
add_test(NAME qizheng.mansion_star COMMAND qizheng_mansion_star_test)

add_executable(qizheng_life_test life_test.cpp)
target_link_libraries(qizheng_life_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.life COMMAND qizheng_life_test)

add_executable(qizheng_self_test self_test.cpp)
target_link_libraries(qizheng_self_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.self COMMAND qizheng_self_test)

add_executable(qizheng_limit_test limit_test.cpp)
target_link_libraries(qizheng_limit_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.limit COMMAND qizheng_limit_test)

add_executable(qizheng_ganzhi_test ganzhi_test.cpp)
target_link_libraries(qizheng_ganzhi_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.ganzhi COMMAND qizheng_ganzhi_test)

add_executable(qizheng_four_pillars_test four_pillars_test.cpp)
target_link_libraries(qizheng_four_pillars_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.four_pillars COMMAND qizheng_four_pillars_test)

add_executable(qizheng_huayao_test huayao_test.cpp)
target_link_libraries(qizheng_huayao_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.huayao COMMAND qizheng_huayao_test)

add_executable(qizheng_shensha_test shensha_test.cpp)
target_link_libraries(qizheng_shensha_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.shensha COMMAND qizheng_shensha_test)

add_executable(qizheng_dignity_test dignity_test.cpp)
target_link_libraries(qizheng_dignity_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.dignity COMMAND qizheng_dignity_test)

add_executable(qizheng_helper_test helper_test.cpp)
target_link_libraries(qizheng_helper_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.helper COMMAND qizheng_helper_test)

add_executable(qizheng_ziqi_test ziqi_test.cpp)
target_link_libraries(qizheng_ziqi_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.ziqi COMMAND qizheng_ziqi_test)

add_executable(qizheng_chart_test chart_test.cpp)
target_link_libraries(qizheng_chart_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.chart COMMAND qizheng_chart_test)

add_executable(qizheng_western_test western_test.cpp)
target_link_libraries(qizheng_western_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.western COMMAND qizheng_western_test)

add_executable(qizheng_acg_timing_test acg_timing_test.cpp)
target_link_libraries(qizheng_acg_timing_test PRIVATE Qizheng::Ephemeris)
add_test(NAME qizheng.acg_timing COMMAND qizheng_acg_timing_test)

add_executable(qizheng_chart_jpl_test chart_jpl_test.cpp)
target_link_libraries(qizheng_chart_jpl_test PRIVATE Qizheng::Ephemeris)
target_compile_definitions(qizheng_chart_jpl_test PRIVATE
    QIZHENG_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME qizheng.chart_jpl COMMAND qizheng_chart_jpl_test)
set_tests_properties(qizheng.chart_jpl PROPERTIES SKIP_RETURN_CODE 77)
