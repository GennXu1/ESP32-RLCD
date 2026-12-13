# ESP32 RLCD Project - Top level CMakeLists.txt
cmake_minimum_required(VERSION 3.16)

# 设置项目名称
set(EXTRA_COMPONENT_DIRS "")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32_rlcd_st7305)
