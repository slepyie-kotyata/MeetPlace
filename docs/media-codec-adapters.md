# Media codec adapters: PoC

`OpusCodec` is an isolated, stateful software codec prototype. Each stream
needs its own instance, accessed from one thread. It accepts exactly 960 signed
16-bit mono samples at 48 kHz (20 ms), and returns an Opus packet. The decoder
accepts non-empty packets of at most 1275 bytes and returns decoded samples;
invalid input and codec errors are reported as exceptions. Packet loss
concealment, resampling, device capture, RTP timestamps and audio playback are
not implemented. Opus is lossy and introduces codec delay.

The build fetches libopus 1.5.2 at commit
`5ec2f3c915d0529b94a3a302969c673531654824` from its upstream Git repository.
Git and a C compiler are required in addition to the existing project build
tools. Opus is built statically with intrinsics disabled for this PoC to avoid
an upstream ARM runtime-detection configuration issue; CPU performance has not
been measured. libopus uses a BSD-style license; see `COPYING` in the fetched
source. This note is not a complete distribution or patent review.

Build and run the tests with the normal project CMake and CTest commands. The
codec test needs no devices, external FFmpeg or network after dependencies have
been fetched. macOS has been tested locally; Windows and Linux builds still need
CI confirmation. OpenH264, real WebRTC codec streams and end-to-end media are
not yet implemented or validated.
