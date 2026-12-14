# Copyright 2026 zeroshiki-muse
#
# This file is a part of gr-isdbt-jp
#
# SPDX-License-Identifier: GPL-3.0-or-later
#
# rx1seg: standalone 1seg receiver (C++). No Python at run time.
# The osmosdr source block is found through its pkg-config file.

find_package(PkgConfig REQUIRED)
pkg_check_modules(OSMOSDR REQUIRED gnuradio-osmosdr)

add_executable(rx1seg rx1seg.cc)
target_link_libraries(rx1seg
    gnuradio-isdbt
    gnuradio::gnuradio-runtime
    gnuradio::gnuradio-blocks
    gnuradio::gnuradio-fft
    gnuradio::gnuradio-filter
    gnuradio::gnuradio-fec
    ${OSMOSDR_LIBRARIES}
)
install(TARGETS rx1seg DESTINATION ${GR_RUNTIME_DIR})
