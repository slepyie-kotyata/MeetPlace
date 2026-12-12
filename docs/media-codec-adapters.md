# Media codec adapters: PoC

`OpusCodec` is an isolated, stateful software codec prototype. Each stream
needs its own instance, accessed from one thread. It accepts exactly 960 signed
16-bit mono samples at 48 kHz (20 ms), and returns an Opus packet. The decoder
accepts non-empty packets of at most 1275 bytes and returns decoded samples;
invalid input and codec errors are reported as exceptions. Packet loss
concealment, resampling, device capture, RTP timestamps and audio playback are
not implemented. Opus is lossy and introduces codec delay.

`OpusFrameEncoder` collects variable-size 48 kHz mono input into 960-sample
frames and returns encoded packets with sample-clock timestamps starting at
zero; an input chunk is limited to one second. An RTP sender must establish its
own timestamp base and account for stream lifetime and discontinuities.

The build fetches libopus 1.5.2 at commit
`5ec2f3c915d0529b94a3a302969c673531654824` from its upstream Git repository.
Git and a C compiler are required in addition to the existing project build
tools. Opus is built statically with intrinsics disabled for this PoC to avoid
an upstream ARM runtime-detection configuration issue; CPU performance has not
been measured. libopus uses a BSD-style license; see `COPYING` in the fetched
source. This note is not a complete distribution or patent review.

Build and run the tests with the normal project CMake and CTest commands. The
codec test needs no devices, external FFmpeg or network after dependencies have
been fetched. On commit `f19f148`, the complete build and all 10 CTest tests
passed in an Ubuntu 24.04 x86-64 container with Qt 6.10, running under Docker
emulation on macOS. This is not a physical Linux-device or CI test. The build
and tests also passed locally on macOS; Windows and three-platform CI still need
confirmation. `media-track-tests` also sends one real encoded Opus packet
and one H.264 access unit through two local PeerManagers, then decodes each on
the receiver. `bidirectional-codec-tests` additionally exchanges five real
frames in each direction on sendrecv tracks, checks timestamps, keyframes,
SPS/PPS and reconnects once. Its fixed H.264 SDP profile-level-id `42c00d`
matches the SPS of the tested 160x120/30 fps encoder; it is not a general
negotiation policy. Neither test validates packet loss, signaling, devices,
TURN, real-time pacing, long calls or end-to-end media.

OpenH264 2.5.0 is fetched at commit `8c7008aeb6335e7d36ab0d9a023a63f82a8eaac0`.
As upstream has no CMake project, `cmake/OpenH264.cmake` builds the portable C++
sources from its pinned Meson manifests as separate modules. Assembly and SIMD
optimizations are intentionally omitted; performance and all platform builds
must be checked before adopting this approach. The upstream source uses a
BSD-style license; see `LICENSE`. Building from source does not confer Cisco's
binary distribution patent coverage. H.264 patent and distribution obligations
must be reviewed separately before distribution.

`H264Codec` accepts tightly packed I420 and emits one Annex B access unit per
frame, possibly empty when the encoder skips a frame. It decodes an access unit
into owned I420 pixels, and provides an explicit keyframe request. Instances are
stateful and single-threaded. Packet loss, keyframe signaling, negotiation,
device formats and multi-platform packaging are outside this adapter.

`VideoFrameConverter` is an experimental CPU fallback between `QVideoFrame`
and tightly packed I420. The capture path goes through Qt's `toImage()` and
RGBA8888, then converts to limited-range BT.601; the output path copies I420
into an owned Qt frame with BT.601/video-range metadata. It rejects odd
dimensions and frames outside 16–4096 pixels. This path copies and converts
whole frames and is not yet connected to devices, a worker queue or QML. Qt
backend color conversion, GPU-backed frames, rotation and performance require
real-device testing on all platforms.

`PcmConverter` is an experimental streaming converter for interleaved Qt PCM
(UInt8, Int16, Int32 or Float; 1–8 channels), averaging channels to mono and
linearly interpolating to 48 kHz. It carries partial frames and interpolation
state across chunks; one input sample is retained for interpolation. This simple
resampler has no anti-alias filter, so downsampling quality is not suitable to
assume for production. It is not connected to capture or playback; device
formats, bounded queues, quality, drift and lifecycle still need validation.
`AudioCaptureEncoder` can subscribe to `AudioManager` PCM, but is not yet
owned or started by a call. Its sample clock continues across capture resets,
but does not account for elapsed time while capture is stopped; a real call
still needs a discontinuity and RTP clock policy.

## Track and audio queue lifecycle audit

In the pinned libdatachannel revision, `Track::sendFrame` copies the frame and
returns `void`: a non-throwing call does not confirm transport delivery, and
`isOpen()` is only a snapshot. Closing a track resets its callbacks; frame
callbacks use libdatachannel's synchronized callback wrapper. The incoming
adapter additionally closes its decoder under a mutex and its mailbox before
session teardown. The mailbox bounds pending PCM to 500 ms, suppresses queued
delivery after close, and reports a full queue separately from a fatal posting
error. This is tail dropping, not jitter buffering or packet-loss concealment.
The track test exercises overflow with a real encoded packet, but does not
prove bounded end-to-end latency or device playback.

`LatestVideoFrame` retains a `QVideoFrame`, not necessarily independent CPU
pixels. It must not be used to move an arbitrary GPU-backed frame to an encoder
thread without a backend-safe ownership and mapping strategy. Likewise, the
current audio playback requires 48 kHz mono PCM16 support on the selected output
device; no output conversion, jitter handling or timestamp scheduling is
implemented. These components are prototypes, not an integrated call.
