#!/usr/bin/env python3
"""Put the wake and low-battery clips, and the personalities, on the S3-Zero.

Collects them from the other experiments (nothing is copied into git):
    ../06-clips-from-flash/data/1-wake.wav         -> /wake.wav          (run make_clips.py there first)
    ../06-clips-from-flash/data/6-low-battery.wav  -> /low-battery.wav
    ../12-personalities/data/personalities.json    -> /personalities.json
packs them into a LittleFS image for the Minimal SPIFFS partition scheme and flashes it.

Uses mklittlefs and esptool from the installed esp32 board package, so there is
nothing extra to install. Close the Serial Monitor first, then:

    python3 upload_data.py                     # finds the port itself
    python3 upload_data.py --port /dev/cu.usbmodem1101
    python3 upload_data.py --build-only        # check the size, no board needed

The offset and size come from the Minimal SPIFFS partition scheme (4 MB flash), as in Experiment 13.
Uploading a sketch leaves the files in place. This REPLACES everything in the file area,
including personalities saved from the settings page: copy them from the page first if you changed them.
"""
import argparse
import glob
import subprocess
import sys
import shutil
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ARDUINO = Path.home() / "Library" / "Arduino15" / "packages" / "esp32"  # macOS


def newest(pattern):
    found = sorted(ARDUINO.glob(pattern), key=lambda p: [int(n) if n.isdigit() else 0 for n in p.parts[-2].replace("-", ".").split(".")])
    if not found:
        sys.exit(f"Not found: {ARDUINO / pattern}\nIs the esp32 board package installed?")
    return found[-1]


def filesystem_partition():
    csv = sorted(ARDUINO.glob("hardware/esp32/*/tools/partitions/min_spiffs.csv"))
    if not csv:
        sys.exit("Cannot find the board package's min_spiffs.csv.")
    for line in csv[-1].read_text().splitlines():
        fields = [f.strip() for f in line.split(",")]
        if fields[0] == "spiffs":  # the name LittleFS.begin() looks for
            return int(fields[3], 16), int(fields[4], 16)
    sys.exit(f"No 'spiffs' partition in {csv[-1]}")


def find_port():
    ports = glob.glob("/dev/cu.usbmodem*")
    if len(ports) != 1:
        sys.exit(f"Found {len(ports)} USB boards {ports}: plug in one, or pass --port.")
    return ports[0]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--port")
    p.add_argument("--build-only", action="store_true")
    args = p.parse_args()

    sources = {
        "wake.wav": HERE.parent / "06-clips-from-flash" / "data" / "1-wake.wav",
        "low-battery.wav": HERE.parent / "06-clips-from-flash" / "data" / "6-low-battery.wav",
        "personalities.json": HERE.parent / "12-personalities" / "data" / "personalities.json",
    }
    offset, size = filesystem_partition()

    with tempfile.TemporaryDirectory() as tmp:
        data = Path(tmp) / "data"
        data.mkdir()
        used = 0
        for name, src in sources.items():
            if src.is_file():
                shutil.copy(src, data / name)
                used += src.stat().st_size
                print(f"  {name:20} from {src.relative_to(HERE.parent)}")
            else:
                print(f"  {name:20} missing ({src.relative_to(HERE.parent)}): the sketch does without it")
        if not any(data.iterdir()):
            sys.exit("Nothing to upload.")
        print(f"{used / 1024:.0f} KB of {size / 1024:.0f} KB")
        image = Path(tmp) / "littlefs.bin"
        made = subprocess.run([str(newest("tools/mklittlefs/*/mklittlefs")), "-c", str(data),
                               "-p", "256", "-b", "4096", "-s", str(size), str(image)])
        if made.returncode:
            sys.exit("The files do not fit, or mklittlefs failed.")
        if args.build_only:
            print(f"Image built ({size} bytes, goes at {offset:#x}). Not flashed.")
            return
        done = subprocess.run([str(newest("tools/esptool_py/*/esptool")), "--chip", "esp32s3",
                               "--port", args.port or find_port(), "--baud", "921600",
                               "write-flash", hex(offset), str(image)])
        sys.exit(done.returncode)


if __name__ == "__main__":
    main()
