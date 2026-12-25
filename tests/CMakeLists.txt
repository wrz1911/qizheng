add_executable(qizheng_smoke_test smoke.cpp)
target_link_libraries(qizheng_smoke_test PRIVATE Qizheng::Core)
add_test(NAME qizheng.smoke COMMAND qizheng_smoke_test)
