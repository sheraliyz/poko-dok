cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Faqat kerakli qismlar yigʻiladi: tezroq va kichikroq chiqadi
idf_build_set_property(MINIMAL_BUILD ON)
project(poko-dok)
