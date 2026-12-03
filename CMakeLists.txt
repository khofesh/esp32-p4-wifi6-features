# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
#
# ESP-IDF project for the Waveshare ESP32-P4-WIFI6 hardware verification
# firmware. See specs/001-sd-audio-wifi-test/plan.md.
cmake_minimum_required(VERSION 3.22)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# Trim the build to main and its dependencies.
idf_build_set_property(MINIMAL_BUILD ON)
project(hw_verify)
