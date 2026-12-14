// Copyright 2026 zeroshiki-muse
//
// This file is a part of gr-isdbt-jp
//
// SPDX-License-Identifier: GPL-3.0-or-later
//
// rx1seg: standalone 1seg (ISDB-T) receiver.
//
// Builds the same 1seg flowgraph as examples/rx_1seg_demo.grc
// (and the Python scripts rx1seg_live.py / rx1seg_test.py) using
// only C++ block make() calls, and writes the MPEG-TS to a file or
// FIFO. No Python interpreter is needed at run time.
//
// Stdout protocol (every line is flushed immediately):
//   RX1SEG RUNNING freq=<hz> cp=<cp> gain=<g>/<if>/<bb> -> <output>
//     printed once after the flowgraph starts.
//   RX1SEG LOCKED
//     printed when tmcc_decoder_1seg::locked() changes false -> true.
//   RX1SEG UNLOCKED
//     printed when locked() changes true -> false, and once if the
//     receiver is still unlocked 5 seconds after start (initial
//     state report, so a parent process learns "no signal" instead
//     of waiting forever for a transition that never comes).
//   RX1SEG DONE
//     printed once after the flowgraph stopped cleanly.
// The tmcc decoder itself also prints "TMCC OK" lines and a TMCC
// ANALYSIS dump to stdout (upstream behaviour, kept as-is). Those
// lines do NOT carry the "RX1SEG " prefix, so a parent process can
// tell the status lines apart by the prefix.
//
// Exit behaviour:
//   * SIGINT / SIGTERM stop the flowgraph cleanly and exit 0.
//   * If the parent process dies (getppid() == 1) the receiver
//     exits as well, so the dongle is released instead of orphaning.
//   * --duration N stops after N seconds and exits 0.
// The output path may be a FIFO. Like the Python version, the file
// sink opens the FIFO in its constructor, which blocks until a
// reader opens it: the reader must open the FIFO before (or while)
// rx1seg starts.

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <getopt.h>
#include <iostream>
#include <string>
#include <thread>
#include <unistd.h>

#include <gnuradio/top_block.h>
#include <gnuradio/blocks/file_sink.h>
#include <gnuradio/blocks/vector_to_stream.h>
#include <gnuradio/filter/fir_filter_blk.h>
#include <gnuradio/fft/window.h>
#include <gnuradio/filter/firdes.h>
#include <gnuradio/isdbt/ofdm_synchronization_1seg.h>
#include <gnuradio/isdbt/tmcc_decoder_1seg.h>
#include <gnuradio/isdbt/frequency_deinterleaver_1seg.h>
#include <gnuradio/isdbt/time_deinterleaver_1seg.h>
#include <gnuradio/isdbt/symbol_demapper_1seg.h>
#include <gnuradio/isdbt/bit_deinterleaver.h>
#include <gnuradio/isdbt/viterbi_decoder.h>
#include <gnuradio/isdbt/byte_deinterleaver.h>
#include <gnuradio/isdbt/energy_descrambler.h>
#include <gnuradio/isdbt/reed_solomon_dec_isdbt.h>
#include <osmosdr/source.h>

namespace {

std::atomic<bool> g_stop_requested{false};

void on_signal(int) { g_stop_requested.store(true); }

void install_signal_handlers()
{
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
}

void usage(const char* prog)
{
    std::cerr << "Usage: " << prog << " [options] <freq_hz> <output>\n"
              << "  <freq_hz>   centre frequency in Hz (e.g. 557100857 for ch27)\n"
              << "  <output>    MPEG-TS output path (regular file or FIFO)\n"
              << "Options:\n"
              << "  --cp <float>        cyclic prefix length, default 0.125 (GI 1/8)\n"
              << "  --gain <float>      RF gain, default 10\n"
              << "  --if-gain <float>   IF gain, default 20\n"
              << "  --bb-gain <float>   baseband gain, default 20\n"
              << "  --duration <secs>   stop after N seconds (default 0 = run until stopped)\n"
              << "  --help              show this help\n";
}

struct Options {
    double freq_hz = 0;
    std::string output;
    float cp = 0.125f;
    double gain = 10;
    double if_gain = 20;
    double bb_gain = 20;
    double duration = 0;
};

bool parse_args(int argc, char* argv[], Options& opt)
{
    static const struct option long_options[] = {
        {"cp", required_argument, nullptr, 'c'},
        {"gain", required_argument, nullptr, 'g'},
        {"if-gain", required_argument, nullptr, 'i'},
        {"bb-gain", required_argument, nullptr, 'b'},
        {"duration", required_argument, nullptr, 'd'},
        {"help", no_argument, nullptr, 'h'},
        {nullptr, 0, nullptr, 0},
    };
    int c;
    while ((c = getopt_long(argc, argv, "c:g:i:b:d:h", long_options, nullptr)) != -1) {
        switch (c) {
        case 'c': opt.cp = static_cast<float>(std::atof(optarg)); break;
        case 'g': opt.gain = std::atof(optarg); break;
        case 'i': opt.if_gain = std::atof(optarg); break;
        case 'b': opt.bb_gain = std::atof(optarg); break;
        case 'd': opt.duration = std::atof(optarg); break;
        case 'h': usage(argv[0]); std::exit(0);
        default: return false;
        }
    }
    if (optind + 2 != argc)
        return false;
    opt.freq_hz = std::atof(argv[optind]);
    opt.output = argv[optind + 1];
    if (opt.freq_hz <= 0 || opt.cp <= 0 || opt.cp >= 1 || opt.gain < 0 ||
        opt.if_gain < 0 || opt.bb_gain < 0 || opt.duration < 0)
        return false;
    return true;
}

} // namespace

int main(int argc, char* argv[])
{
    // Unbuffered stdout so both the status lines below and the tmcc
    // decoder's printf() lines reach a pipe promptly.
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    Options opt;
    if (!parse_args(argc, argv, opt)) {
        usage(argv[0]);
        return 2;
    }
    install_signal_handlers();

    const int mode = 3;
    const double samp_rate = 6.4e6 * 80 / 63 / 8;

    gr::top_block_sptr tb;
    gr::isdbt::tmcc_decoder_1seg::sptr tmcc;
    try {
        tb = gr::make_top_block("rx1seg");
        auto src = osmosdr::source::make("numchan=1");
        src->set_sample_rate(samp_rate);
        src->set_center_freq(opt.freq_hz, 0);
        src->set_freq_corr(0, 0);
        src->set_gain(opt.gain, 0);
        src->set_if_gain(opt.if_gain, 0);
        src->set_bb_gain(opt.bb_gain, 0);
        src->set_antenna("", 0);
        src->set_bandwidth(0, 0);
        auto lpf = gr::filter::fir_filter_ccf::make(
            1, gr::filter::firdes::low_pass(1, samp_rate, 250e3, 50e3,
                                            gr::fft::window::WIN_HAMMING, 6.76));
        auto sync = gr::isdbt::ofdm_synchronization_1seg::make(mode, opt.cp);
        tmcc = gr::isdbt::tmcc_decoder_1seg::make(mode, true);
        auto freq_deint = gr::isdbt::frequency_deinterleaver_1seg::make(mode);
        auto time_deint = gr::isdbt::time_deinterleaver_1seg::make(mode, 4);
        auto demap = gr::isdbt::symbol_demapper_1seg::make(mode, 4);
        auto bit_deint = gr::isdbt::bit_deinterleaver::make(mode, 1, 4);
        auto vit = gr::isdbt::viterbi_decoder::make(4, 1);
        auto byte_deint = gr::isdbt::byte_deinterleaver::make();
        auto descr = gr::isdbt::energy_descrambler::make();
        auto rs = gr::isdbt::reed_solomon_dec_isdbt::make();
        auto v2s = gr::blocks::vector_to_stream::make(sizeof(char), 188);
        // NOTE: the file sink opens the output file in its
        // constructor. For a FIFO this blocks until a reader opens
        // it, so the reader must open the FIFO before (or while)
        // rx1seg starts -- the same contract as rx1seg_live.py.
        auto sink = gr::blocks::file_sink::make(sizeof(char), opt.output.c_str(), false);
        tb->connect(src, 0, lpf, 0);
        tb->connect(lpf, 0, sync, 0);
        tb->connect(sync, 0, tmcc, 0);
        tb->connect(tmcc, 0, freq_deint, 0);
        tb->connect(freq_deint, 0, time_deint, 0);
        tb->connect(time_deint, 0, demap, 0);
        tb->connect(demap, 0, bit_deint, 0);
        tb->connect(bit_deint, 0, vit, 0);
        tb->connect(vit, 0, byte_deint, 0);
        tb->connect(byte_deint, 0, descr, 0);
        tb->connect(descr, 0, rs, 0);
        tb->connect(rs, 0, v2s, 0);
        tb->connect(v2s, 0, sink, 0);
    } catch (const std::exception& e) {
        std::cerr << "RX1SEG ERROR: " << e.what() << std::endl;
        return 1;
    }

    const auto start_time = std::chrono::steady_clock::now();
    try {
        tb->start();
        std::cout << "RX1SEG RUNNING freq=" << static_cast<long long>(opt.freq_hz)
                  << " cp=" << opt.cp << " gain=" << opt.gain << "/"
                  << opt.if_gain << "/" << opt.bb_gain << " -> " << opt.output
                  << std::endl;

        bool locked = false;
        bool announced_unlocked = false;
        while (!g_stop_requested.load()) {
            // Parent died -> we are reparented to init (pid 1). Exit so
            // the dongle is released instead of orphaning the receiver.
            if (::getppid() == 1) {
                std::cout << "RX1SEG parent gone, exiting" << std::endl;
                break;
            }
            const double elapsed = std::chrono::duration<double>(
                std::chrono::steady_clock::now() - start_time).count();
            if (opt.duration > 0 && elapsed >= opt.duration)
                break;
            const bool now_locked = tmcc->locked();
            if (now_locked && !locked)
                std::cout << "RX1SEG LOCKED" << std::endl;
            else if (!now_locked && locked)
                std::cout << "RX1SEG UNLOCKED" << std::endl;
            locked = now_locked;
            if (!locked && !announced_unlocked && elapsed >= 5.0) {
                std::cout << "RX1SEG UNLOCKED" << std::endl;
                announced_unlocked = true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        tb->stop();
        tb->wait();
    } catch (const std::exception& e) {
        std::cerr << "RX1SEG ERROR: " << e.what() << std::endl;
        try {
            tb->stop();
            tb->wait();
        } catch (...) {
        }
        return 1;
    }
    std::cout << "RX1SEG DONE" << std::endl;
    return 0;
}
