### ISDB-T transceiver in GNU Radio

### gr-isdbt-jp — Japan fork

This repository is a Japan-oriented fork of
[git-artes/gr-isdbt](https://github.com/git-artes/gr-isdbt) (branch
`revival-1seg`), maintained for receiving Japanese ISDB-T broadcasts
(ARIB STD-B31) — in particular 1-seg reception of Japanese TV with an
RTL-SDR. It is based on the upstream `revival-1seg` branch, which
revived the 1-seg receiver, and adds the following on top of upstream:

- **TMCC lock API**: `isdbt.tmcc_decoder_1seg` gains a `locked()`
  method (C++ `virtual bool locked() const`, also exposed to Python)
  that reports whether a valid TMCC frame has been received recently.
  It returns `True` once TMCC sync is achieved and automatically
  returns `False` again if no valid TMCC frame arrives for more than
  two frames (> 408 symbols), so a receiver application can detect
  signal lock programmatically instead of watching the `TMCC OK`
  console output. The console output is unchanged.
- **rx1seg standalone receiver**: a C++ command-line 1seg receiver
  (`apps/rx1seg.cc`, installed as `/usr/bin/rx1seg`) that builds the
  same flowgraph with only C++ block `make()` calls -- no Python
  interpreter is needed at run time. It reports TMCC lock on stdout
  (`RX1SEG LOCKED` / `RX1SEG UNLOCKED`, see "rx1seg" below).
- **Debian packaging**: a `.deb` package can be built with CPack (see
  "Installing the .deb package" below) and prebuilt packages are
  attached to the
  [releases](https://github.com/zeroshiki-muse/gr-isdbt-jp/releases).

Upstream authorship and license are unchanged: the original work is by
Federico La Rocca et al., Universidad de la Republica, Uruguay, and
the code remains GPL-3.0-or-later (see LICENSE and COPYING).

**An open source implementation of a transceiver (i.e. receiver and transmitter) for the Digital Television standard ISDB-T (ARIB's STD-B31) in GNU Radio.**

**If you find the code useful, please consider starring the repository and/or citing our research paper (e.g. https://iie.fing.edu.uy/publicaciones/2020/LFAIM20/ regarding the transmitter or https://iie.fing.edu.uy/publicaciones/2016/LFGGB16/ regarding the receiver).**

**IMPORTANT**: It should work for all versions of GNU Radio starting at 3.7. Switch to the corresponding branch if using either GNU Radio 3.7 or 3.8. If you're using 3.9 or above, the master branch should work fine. It's been tested in Ubuntu 22.04 and 24.04.

Here in Uruguay we use the so-called "international" version, or ISDB-Tb (ABNT NBR 15601). However, the transmission scheme is exactly the same as in the original version, thus both references are equivalent.  

Since ISDB-T is similar to DVB-T, some of our blocks are heavily based on Bogdan Diaconescu's (BogdanDIA on github) DVB-T implementation (see https://github.com/BogdanDIA/gr-dvbt, which is now part of GNU Radio's base code). The transmitter side is based on the work of Javier and Santiago at https://github.com/jhernandezbaraibar/gr-isdbt-Tx. 

Any help and/or feedback is  welcome. 

**Notes and examples**

The **receiver** is now complete and tested. It is capable of demodulating the complete and 1-seg ISDB-T spectrum and its operation is such that a i5 PC is capable of showing the HD signal on-line. We foresee four modes of operation: 
- **Obtaining the transmission parameters.** ISDB-T has several transmission parameters which may be selected by the transmitter and may (and probably will) change among channels and segments. Our current implementation is not yet capable of automatically changing its parameters, and it's up to the user to configure the receiver correctly. However, a simple example is provided (see examples/obtaining_parameters.grc) which may be used to obtain such parameters. Transmission mode and CP length should be changed until a clear peak is viewed. Then, the OFDM Synchronization block should be configured accordingly, which will result in the TMCC Decoder printing the rest of the parameters. 
- **Vector Analyzer.** See examples/viewing_the_constellation.grc on how to view the received complex symbols. The receiver has been tested with all three transmission modes (2k, 4k and 8k FFT) and several CP lengths.  
- **Complete decoding and displaying the video/audio.** The receiver is capable of displaying on-line whole segments. **If a 1-seg transmission is present, the example in examples/rx_1seg_demo.grc may be used to decode it (it has been tested with a RTL cheap SDR)**. Layer B is decoded in examples/rx_demo.grc. Note that the transmission's parameters should be set accordingly by using examples/obtaining_parameters.grc. The output of both flowgraphs is a Transport Stream file which may be played by ffplay or mplayer (for instance). If before executing the flowgraph we create the file as a pipe (mkfifo test_out.ts), it should display the video online.   
- **Signal analyzer.** Our actual objective with the project is to develop a relatively inexpensive ISDB-T measurement equipment. In examples/fullseg_receiver_and_measurements.grc we present a flowgraph which measures several indicators, such as pre and post Viterbi BER, MER, channel frequency response, etc. In order to use it **you should install our accompanying OOT module gr-mer** (available at https://github.com/git-artes/gr-mer).  

The **transmitter** is complete and tested. It is currently capable of the following: 
- It works perfectly fine on software together with the receiver (see examples/full_transceiver.grc). A transport stream file to be used in this example is available on the project's webpage. If you are not interested in "seeing" a video image, simply feed it with random bytes. 
- Over the air transmission. We are currently able to transmit and receive the signal with SDRs (a B200 worked best for us as a transmitter) and we are successfully testing it on commercial TVs (see examples/tx_demo.grc which uses the TS files we share in our webpage). Please send us your feedback, **we are very interested**. 
- If you want to transmit your own videos (or your webcam) you may follow our step-by-step guide in https://iie.fing.edu.uy/investigacion/grupos/artes/wp-content/uploads/sites/13/2019/12/transmitting_webcam_or_videos.pdf. 

For more information (papers, recordings of ISDB-T signals, etc.) please visit our webpage: http://iie.fing.edu.uy/investigacion/grupos/artes/gr-isdbt/.    

**Build instructions**

For a system wide installation:

    git clone https://github.com/git-artes/gr-isdbt.git  
    cd gr-isdbt  
    mkdir build  
    cd build  
    cmake ../  
    make && sudo make install  

For a user space installation, or GNU Radio installed in a location different from the default location /usr/local:

    git clone https://github.com/git-artes/gr-isdbt.git  
    cd gr-isdbt  
    mkdir build  
    cd build  
    cmake -DCMAKE_INSTALL_PREFIX=<your_GNURadio_install_dir> ../
    make
    make install  

Please note that if you used PyBOMBS to install GNU Radio the DCMAKE_INSTALL_PREFIX should point to the PyBOMBS prefix. 

On Debian/Ubuntu based distributions, you may have to run:

    sudo ldconfig  

**Installing the .deb package (Ubuntu 26.04, amd64)**

Download `gr-isdbt-jp_1.1-1_amd64.deb` from the
[latest release](https://github.com/zeroshiki-muse/gr-isdbt-jp/releases/latest)
and install it with:

    sudo apt install ./gr-isdbt-jp_1.1-1_amd64.deb

This pulls in GNU Radio (`gnuradio`) if not already installed, and
installs the library to `/usr/lib/x86_64-linux-gnu/`, the Python
module to `/usr/lib/python3/dist-packages/gnuradio/isdbt`, the GRC
block descriptions so `isdbt` appears in GNU Radio Companion, and
the `rx1seg` receiver to `/usr/bin/rx1seg`. No `PYTHONPATH` setup
is needed.

To build the .deb yourself:

    git clone https://github.com/zeroshiki-muse/gr-isdbt-jp.git
    cd gr-isdbt-jp
    mkdir build-deb && cd build-deb
    cmake -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release \
          -DGR_PYTHON_DIR=lib/python3/dist-packages ..
    make -j$(nproc)
    cpack -G DEB

(The `-DGR_PYTHON_DIR=lib/python3/dist-packages` flag is required on
Debian/Ubuntu; without it the Python module lands in
`lib/python3.14/site-packages`, which is not on `sys.path`.)

**rx1seg standalone 1seg receiver**

`rx1seg` receives one 1seg channel with an RTL-SDR and writes the
MPEG-TS to a file or FIFO. It is the C++ equivalent of
`examples/rx_1seg_demo.grc` (mode 3, 1,015,873 Hz sample rate,
GI 1/8) and needs no Python at run time:

    rx1seg [--cp 0.125] [--gain 10] [--if-gain 20] [--bb-gain 20]
           [--duration SECS] <freq_hz> <output>

    rx1seg --duration 30 557100857 /tmp/ch27.ts   # ch27, 30 seconds
    rx1seg 557100857 /tmp/live.ts                 # run until killed

The centre frequency is the value to tune to; RTL-SDR dongles
typically tune slightly high, so request the nominal centre
frequency with the measured offset applied (e.g. ch27 nominal
557,142,857 Hz is requested as 557,100,857 Hz on a dongle that
tunes ~+75 ppm high).

Stdout protocol (every line is flushed immediately; lines without
the `RX1SEG ` prefix come from the tmcc decoder, e.g. `TMCC OK`):

    RX1SEG RUNNING freq=<hz> cp=<cp> gain=<g>/<if>/<bb> -> <output>
    RX1SEG LOCKED      # locked() changed false -> true
    RX1SEG UNLOCKED    # locked() changed true -> false, or still
                       # unlocked 5 seconds after start
    RX1SEG DONE        # flowgraph stopped cleanly

`rx1seg` stops cleanly on SIGINT/SIGTERM, after `--duration`
seconds, or when its parent process dies. The output may be a
FIFO; the reader must open the FIFO before (or while) `rx1seg`
starts, because the file sink opens it in its constructor and
blocks until a reader appears.

**Remarks**
- Instructions above assume you have downloaded and compiled GNU Radio (either with the build-gnuradio script or with PyBOMBS). If you've used a pre-compiled binary package (like in $ sudo apt-get install gnuradio), then you should also install gnuradio-dev (and naturally cmake and git, if they were not installed, plus libboost-all-dev, libcppunit-dev, liblog4cpp5-dev, swig, liborc-dev and libgsl-dev). A one-liner for all these is `$sudo apt-get install gnuradio-dev cmake git libboost-all-dev libcppunit-dev liblog4cpp5-dev swig liborc-dev libgsl-dev clang-format`.
- The above build instructions are general. You may accelerate the compilation time by using the -j flag. Please visit http://www.math-linux.com/linux/tip-of-the-day/article/speedup-gnu-make-build-and-compilation-process for a guide.   
- Note that gr-isdbt makes heavy use of VOLK. A profile should be run to make the best out of it. Please visit https://gnuradio.org/redmine/projects/gnuradio/wiki/Volk for instructions, or simply run:   

    volk_profile 


**FAQ**

*Q*: Cmake complains about unmet requirements. What's the problem?   
*A*: You should read the errors carefully (though we reckon they are sometimes mysterious). Most probably is a missing library. Candidates are Boost (in Ubuntu libboost-all-dev) or libcppunit (in Ubuntu libcppunit-dev).   

*Q*: Cmake complains about some Policy CMP0026 and LOCATION target property and who knows what else. Again, what's the problem?  
*A*: This is a problem with using Cmake with a version >= 3, which is installed in Ubuntu 16, for instance. The good news is that you may ignore all these warnings. 

*Q*: It is not compiling. What's the problem?  
*A*: Again, you should read carefully the errors. Again, it's most probably a missing library, for instance log4cpp (in Ubuntu liblog4cpp5-dev). If the problem is with the API of GNU Radio, you should update it.   

*Q*: I got the following error: "ModuleNotFoundError: No module named 'isdbt'". What's wrong? 

*A*: You probably didn't setup the PYTHONPATH correctly. It should include at least /usr/local/lib/python3/dist-packages. For a system-wide solution, you may edit `/etc/environment` and include the following line `PYTHONPATH="$PYTHONPATH:/usr/local/lib/python3/dist-packages"`. 

*Q*: I got the following error: "AttributeError: 'module' object has no attribute 'viterbi_decoder'" (or some other block). Why?  
*A*: This problem may be generated by several factors. Did you "sudo ldconfig"? Do you have PYTHONPATH set? (It should include at least /usr/local/lib/python3/dist-packages). Another possibility is that you don't have swig installed (in this case, you must uninstall gr-isdbt, delete CMakeCache.txt in the build directory, and re-install; that is, after installing swig).   

*Q*: Video is not playing. Why?   
*A*: In our experience, the best player is ffplay, which comes along ffmpeg. You should try it.    

*Q*: It complains about `AttributeError: 'gnuradio.gr.gr_python.logger' object has no attribute 'warning'`. Why?
*A*: This is a bug in certain versions of GNU Radio. See https://github.com/gnuradio/gnuradio/issues/6923 for a solution (or simply turn real-time scheduler to `off`).

IIE Instituto de Ingeniería Eléctrica  
Facultad de Ingeniería  
Universidad de la República  
Montevideo, Uruguay  
http://iie.fing.edu.uy/investigacion/grupos/artes/  
  
Please refer to the LICENSE file for contact information and further credits.   
