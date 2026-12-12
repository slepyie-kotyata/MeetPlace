#!/usr/bin/env python3
"""Offline codec probe; FFmpeg is an external test tool, not a runtime dependency."""

import argparse
import math
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

WIDTH, HEIGHT, FRAMES = 160, 120, 12
RATE, SAMPLES = 48000, 48000


def run(arguments):
    result = subprocess.run(arguments, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if result.returncode:
        raise RuntimeError(result.stderr.decode(errors="replace")[-4000:])
    return result.stdout


def audio_source():
    return b"".join(struct.pack("<h", round(12000 * math.sin(2 * math.pi * 440 * i / RATE)))
                    for i in range(SAMPLES))


def video_source():
    y_size = WIDTH * HEIGHT
    uv_size = y_size // 4
    return b"".join(bytes([40 + i * 12]) * y_size + bytes([100]) * uv_size + bytes([150]) * uv_size
                    for i in range(FRAMES))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ffmpeg", default="ffmpeg")
    parser.add_argument("--video-encoder", default="libx264", choices=("libx264", "libvpx", "h264_videotoolbox"))
    parser.add_argument("--rtp-probe", help="path to h264-rtp-probe; requires an H.264 encoder")
    args = parser.parse_args()
    if args.rtp_probe and args.video_encoder == "libvpx":
        parser.error("--rtp-probe requires an H.264 encoder")
    executable = shutil.which(args.ffmpeg)
    if not executable:
        parser.error("ffmpeg executable not found")
    ffmpeg = [executable, "-hide_banner", "-loglevel", "error", "-nostdin", "-y"]

    with tempfile.TemporaryDirectory(prefix="meetplace-codec-spike-") as directory:
        root = Path(directory)
        audio_in, audio_encoded, audio_out = (root / x for x in ("source.pcm", "encoded.ogg", "decoded.pcm"))
        video_in, video_out = root / "source.yuv", root / "decoded.yuv"
        video_encoded = root / ("encoded.ivf" if args.video_encoder == "libvpx" else "encoded.h264")
        audio_in.write_bytes(audio_source())
        video_in.write_bytes(video_source())
        run(ffmpeg + ["-f", "s16le", "-ar", str(RATE), "-ac", "1", "-i", str(audio_in),
                      "-c:a", "libopus", "-b:a", "64k", "-frame_duration", "20", str(audio_encoded)])
        run(ffmpeg + ["-i", str(audio_encoded), "-f", "s16le", "-ar", str(RATE), "-ac", "1", str(audio_out)])
        decoded = audio_out.read_bytes()
        if len(decoded) != SAMPLES * 2:
            raise RuntimeError(f"unexpected decoded audio length: {len(decoded)} bytes")
        samples = struct.unpack(f"<{SAMPLES}h", decoded)
        rms = math.sqrt(sum(sample * sample for sample in samples) / len(samples))
        if not 1000 < rms < 20000:
            raise RuntimeError(f"unexpected decoded audio RMS: {rms:.1f}")
        run(ffmpeg + ["-f", "rawvideo", "-pixel_format", "yuv420p", "-video_size", f"{WIDTH}x{HEIGHT}",
                      "-framerate", "15", "-i", str(video_in), "-frames:v", str(FRAMES), "-c:v",
                      args.video_encoder, "-g", "15", "-bf", "0", str(video_encoded)])
        if args.rtp_probe:
            reconstructed = root / "reconstructed.h264"
            output = run([args.rtp_probe, str(video_encoded), str(reconstructed)])
            print(output.decode(errors="replace").strip())
            video_encoded = reconstructed
        run(ffmpeg + ["-i", str(video_encoded), "-pix_fmt", "yuv420p", "-f", "rawvideo", str(video_out)])
        decoded_video = video_out.read_bytes()
        frame_size = WIDTH * HEIGHT * 3 // 2
        if len(decoded_video) != frame_size * FRAMES:
            raise RuntimeError(f"unexpected decoded video length: {len(decoded_video)} bytes")
        first = sum(decoded_video[:WIDTH * HEIGHT]) / (WIDTH * HEIGHT)
        last = sum(decoded_video[-frame_size:-frame_size + WIDTH * HEIGHT]) / (WIDTH * HEIGHT)
        if last - first < 80:
            raise RuntimeError("decoded video did not preserve the expected frame progression")
        print(f"Opus: {len(decoded) // 2} samples at {RATE} Hz, RMS {rms:.1f}")
        print(f"{args.video_encoder}: {FRAMES} frames {WIDTH}x{HEIGHT}, luma {first:.1f} → {last:.1f}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError) as error:
        print(f"codec probe failed: {error}", file=sys.stderr)
        sys.exit(1)
