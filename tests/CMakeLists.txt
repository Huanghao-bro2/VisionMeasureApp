# ============================================================================
# tests/CMakeLists.txt —— 单元测试目标（设计文档 §7 tests/ / §20 测试要求）
#
# 约定：
#  - 每个测试是独立可执行文件，含自己的 main()，返回 0 表示全部通过。
#  - 测试目标不使用 Qt；纯几何/判定测试也不依赖 HALCON。
#  - 找线工具测试依赖 HALCON（仅链接；run() 集成路径在运行时 SKIP，不实际调用算子）。
#  - 由根 CMakeLists 的 enable_testing() 启用，可用 `ctest` 运行。
# ============================================================================

set(SRC_DIR "${CMAKE_SOURCE_DIR}/src")

# ---- 纯 C++ 单元测试（无 Qt / 无 HALCON）----
add_executable(geometry_calculator_test
    geometry_calculator_test.cpp
    "${SRC_DIR}/measure/geometry_calculator.cpp")
target_include_directories(geometry_calculator_test PRIVATE "${SRC_DIR}")
add_test(NAME geometry_calculator COMMAND geometry_calculator_test)

add_executable(judge_engine_test
    judge_engine_test.cpp
    "${SRC_DIR}/measure/judge_engine.cpp")
target_include_directories(judge_engine_test PRIVATE "${SRC_DIR}")
add_test(NAME judge_engine COMMAND judge_engine_test)

# ---- 项目配置完整性校验（依赖 QtCore 的 QString，但不依赖 GUI / HALCON）----
add_executable(project_validator_test
    project_validator_test.cpp
    "${SRC_DIR}/manager/project_validator.cpp")
target_include_directories(project_validator_test PRIVATE "${SRC_DIR}")
target_link_libraries(project_validator_test PRIVATE Qt6::Core)
add_test(NAME project_validator COMMAND project_validator_test)
set_tests_properties(project_validator PROPERTIES
    ENVIRONMENT "PATH=${CMAKE_PREFIX_PATH}/bin;$ENV{PATH}")

# ---- 依赖 HALCON 的测试（找线工具元数据/参数存取；run() 运行时 SKIP）----
add_executable(line_measure_tool_test
    line_measure_tool_test.cpp
    "${SRC_DIR}/tools/line_measure_tool.cpp"
    "${SRC_DIR}/manager/image_manager.cpp"
    "${SRC_DIR}/manager/feature_manager.cpp"
    "${SRC_DIR}/halcon/halcon_image_converter.cpp"
    "${SRC_DIR}/halcon/halcon_exception_util.cpp"
    "${SRC_DIR}/common/app_logger.cpp")
target_include_directories(line_measure_tool_test PRIVATE "${SRC_DIR}" ${HALCON_INCLUDE_DIRS})
target_link_libraries(line_measure_tool_test PRIVATE ${HALCON_LIBS})
add_test(NAME line_measure_tool COMMAND line_measure_tool_test)

# ---- 依赖 HALCON 的测试（找一对边工具元数据/类型/参数存取；run() 运行时 SKIP）----
add_executable(edge_pair_measure_tool_test
    edge_pair_measure_tool_test.cpp
    "${SRC_DIR}/tools/edge_pair_measure_tool.cpp"
    "${SRC_DIR}/manager/image_manager.cpp"
    "${SRC_DIR}/manager/feature_manager.cpp"
    "${SRC_DIR}/halcon/halcon_image_converter.cpp"
    "${SRC_DIR}/halcon/halcon_exception_util.cpp"
    "${SRC_DIR}/common/app_logger.cpp")
target_include_directories(edge_pair_measure_tool_test PRIVATE "${SRC_DIR}" ${HALCON_INCLUDE_DIRS})
target_link_libraries(edge_pair_measure_tool_test PRIVATE ${HALCON_LIBS})
add_test(NAME edge_pair_measure_tool COMMAND edge_pair_measure_tool_test)

# ---- HALCON 许可诊断（读一张图验证运行时许可）----
# 需要 HALCON 许可 + 示例图像，属于环境诊断而非纯单元测试，故仅作为可手动运行的
# 目标构建，不注册为自动用例，避免在无许可/无图像的环境下误报失败。
add_executable(license_check license_check.cpp)
target_include_directories(license_check PRIVATE ${HALCON_INCLUDE_DIRS})
target_link_libraries(license_check PRIVATE ${HALCON_LIBS})

# 运行期让链接 HALCON 的测试能定位到运行时 DLL（bin/x64-win64）。
if(WIN32 AND DEFINED HALCON_BIN_DIR)
    set_tests_properties(line_measure_tool edge_pair_measure_tool PROPERTIES
        ENVIRONMENT "PATH=${HALCON_BIN_DIR};$ENV{PATH}")
endif()
