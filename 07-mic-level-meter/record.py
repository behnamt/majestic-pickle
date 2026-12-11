#!/usr/bin/env python3
"""Record 3 s from the pickle's mic and save it as a WAV on the Mac.

Needs 07-mic-level-meter running on the board and the Serial Monitor closed.

    python3 record.py                    # finds the port, saves into recordings/
    python3 record.py --play             # and plays it on the Mac
    python3 record.py --port /dev/cu.usbmodem1101 --out test.wav
"""
import argparse
import glob
import os
import select
import subprocess
import sys
import termios
import time
import tty
import wave
from pathlib import Path


class Port:
    def __init__(self, path):
        try:
            self.fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        except OSError as e:
            sys.exit(f"Cannot open {path}: {e.strerror}. Close the Serial Monitor.")
        tty.setraw(self.fd, termios.TCSANOW)
        self.buf = b""

    def write(self, data):
        os.write(self.fd, data)

    def _fill(self, deadline):
        wait = deadline - time.monotonic()
        if wait <= 0 or not select.select([self.fd], [], [], wait)[0]:
            sys.exit("The board stopped answering. Is the Experiment 07 sketch running?")
        data = os.read(self.fd, 4096)
        if not data:
            sys.exit("The port closed.")
        self.buf += data

    def line(self, timeout):
        deadline = time.monotonic() + timeout
        while b"\n" not in self.buf:
            self._fill(deadline)
        line, self.buf = self.buf.split(b"\n", 1)
        return line.decode(errors="replace").strip()

    def read(self, n, timeout):
        deadline = time.monotonic() + timeout
        while len(self.buf) < n:
            self._fill(deadline)
        data, self.buf = self.buf[:n], self.buf[n:]
        return data


def record(port):
    """Returns (sample rate, 16-bit little-endian mono bytes)."""
    termios.tcflush(port.fd, termios.TCIFLUSH)
    port.write(b"\nr\n")
    deadline = time.monotonic() + 10
    while True:
        line = port.line(max(0.1, deadline - time.monotonic()))
        if line == "REC":
            print("Recording 3 s: speak now.")
        elif line.startswith("PCM "):
            _, size, rate = line.split()
            break
        elif "PSRAM" in line:
            sys.exit(line)
        if time.monotonic() > deadline:
            sys.exit("No recording arrived. Is the Experiment 07 sketch running?")
    pcm = port.read(int(size), 20)
    tail = [port.line(5), port.line(5)]
    if "END" not in tail:
        sys.exit("The transfer was cut short: bytes were lost. Run it again.")
    return int(rate), pcm


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--port")
    p.add_argument("--out", type=Path)
    p.add_argument("--play", action="store_true")
    args = p.parse_args()

    path = args.port
    if not path:
        ports = glob.glob("/dev/cu.usbmodem*")
        if len(ports) != 1:
            sys.exit(f"Found {len(ports)} USB boards {ports}: plug in one, or pass --port.")
        path = ports[0]

    rate, pcm = record(Port(path))
    out = args.out or Path(__file__).resolve().parent / "recordings" / time.strftime("%Y%m%d-%H%M%S.wav")
    out.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(out), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(pcm)
    print(f"Saved {len(pcm) / 2 / rate:.1f} s to {out}")
    if args.play:
        subprocess.run(["afplay", str(out)])


if __name__ == "__main__":
    main()
