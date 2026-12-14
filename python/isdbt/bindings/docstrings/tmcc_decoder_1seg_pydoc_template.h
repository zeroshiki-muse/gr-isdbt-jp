/*
 * Copyright 2025 Free Software Foundation, Inc.
 *
 * This file is part of GNU Radio
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */
#include "pydoc_macros.h"
#define D(...) DOC(gr, isdbt, __VA_ARGS__)
/*
  This file contains placeholders for docstrings for the Python bindings.
  Do not edit! These were automatically extracted during the binding process
  and will be overwritten during the build process
 */

static const char *__doc_gr_isdbt_tmcc_decoder_1seg = R"doc()doc";

static const char *__doc_gr_isdbt_tmcc_decoder_1seg_tmcc_decoder_1seg = R"doc()doc";

static const char *__doc_gr_isdbt_tmcc_decoder_1seg_make = R"doc()doc";

static const char *__doc_gr_isdbt_tmcc_decoder_1seg_locked = R"doc(
Whether a valid TMCC frame has been received recently.

Returns true once a TMCC frame has been received whose sync word
matches and whose BCH parity check passes, and stays true while
such frames keep arriving. It automatically returns to false if
no valid TMCC frame is seen for more than two frames
(2 * 204 symbols).)doc";
