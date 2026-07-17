# ============================================================================
# FindHALCON.cmake - 定位 HALCON 25.11 头文件与库（Windows x64, MSVC）
# 定义：HALCON_INCLUDE_DIRS / HALCON_LIBS / HALCON_BIN_DIR / HALCON_FOUND
# 优先使用环境变量 HALCONROOT，其次使用默认安装路径。
# ============================================================================

set(_halcon_root "$ENV{HALCONROOT}")
if(NOT _halcon_root)
    set(_halcon_root "D:/Halconinstall/HALCON-25.11-Progress")
endif()
file(TO_CMAKE_PATH "${_halcon_root}" _halcon_root)

find_path(HALCON_CPP_INCLUDE_DIR
    NAMES HalconCpp.h
    PATHS "${_halcon_root}/include/halconcpp"
    NO_DEFAULT_PATH)

find_path(HALCON_C_INCLUDE_DIR
    NAMES HalconC.h Halcon.h
    PATHS "${_halcon_root}/include"
    NO_DEFAULT_PATH)

find_library(HALCON_CPP_LIB
    NAMES halconcpp
    PATHS "${_halcon_root}/lib/x64-win64"
    NO_DEFAULT_PATH)

find_library(HALCON_CORE_LIB
    NAMES halcon
    PATHS "${_halcon_root}/lib/x64-win64"
    NO_DEFAULT_PATH)

set(HALCON_BIN_DIR "${_halcon_root}/bin/x64-win64" CACHE PATH "HALCON runtime DLL dir")

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(HALCON
    REQUIRED_VARS HALCON_CPP_INCLUDE_DIR HALCON_C_INCLUDE_DIR HALCON_CPP_LIB HALCON_CORE_LIB)

if(HALCON_FOUND)
    set(HALCON_INCLUDE_DIRS "${HALCON_CPP_INCLUDE_DIR}" "${HALCON_C_INCLUDE_DIR}")
    set(HALCON_LIBS "${HALCON_CPP_LIB}" "${HALCON_CORE_LIB}")
endif()
