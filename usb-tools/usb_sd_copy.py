#!/usr/bin/env python3
"""Copy files from Bruce CYD (SD card or LittleFS) over USB-Serial (115200 baud)."""

import argparse
import base64
import os
import sys
import time
import zlib
from pathlib import Path

try:
    import serial
except ImportError:
    print("Missing pyserial. Install with: python -m pip install pyserial", file=sys.stderr)
    sys.exit(1)


def send_cmd(ser: serial.Serial, cmd: str) -> None:
    ser.reset_input_buffer()
    ser.write((cmd + "\n").encode("utf-8"))
    ser.flush()


def read_line(ser: serial.Serial, timeout_s: float = 15.0) -> str:
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        raw = ser.readline()
        if raw:
            return raw.decode("utf-8", errors="replace").rstrip("\r\n")
    raise TimeoutError(f"Timed out waiting for response from {ser.port}")


def list_dir(ser: serial.Serial, fs_type: str, remote_path: str):
    if not remote_path.startswith("/"):
        remote_path = "/" + remote_path
    send_cmd(ser, f'storage usb_list {fs_type} "{remote_path}"')
    while True:
        line = read_line(ser, 10.0)
        if line == "<<<USB_LIST_BEGIN>>>":
            break
    entries = []
    while True:
        line = read_line(ser, 10.0)
        if line == "<<<USB_LIST_END>>>":
            break
        if line.startswith("ERR\t"):
            raise RuntimeError(line[4:])
        parts = line.split("\t")
        if len(parts) >= 3:
            entries.append((parts[0], parts[1], int(parts[2])))
    return entries


def get_file(ser: serial.Serial, fs_type: str, remote_path: str, out_dir: Path) -> Path:
    if not remote_path.startswith("/"):
        remote_path = "/" + remote_path
    send_cmd(ser, f'storage usb_get {fs_type} "{remote_path}"')
    while True:
        line = read_line(ser, 15.0)
        if line.startswith("<<<USB_FILE_ERR>>>"):
            raise RuntimeError(line)
        if line.startswith("<<<USB_FILE_BEGIN>>>"):
            break
    meta = line.split()
    expected_size = int(meta[1])
    expected_crc = ""

    chunks = []
    while True:
        line = read_line(ser, 30.0)
        if line.startswith("<<<USB_FILE_END>>>"):
            end_parts = line.split()
            if len(end_parts) > 1:
                expected_crc = end_parts[1].strip().upper()
            break
        if line:
            chunks.append(line)

    data = base64.b64decode("".join(chunks))
    if len(data) != expected_size:
        raise RuntimeError(f"Size mismatch for {remote_path}: got {len(data)}, expected {expected_size}")
    actual_crc = f"{zlib.crc32(data) & 0xFFFFFFFF:08X}"
    if expected_crc and actual_crc != expected_crc:
        raise RuntimeError(f"CRC32 mismatch for {remote_path}: {actual_crc} != {expected_crc}")

    rel = remote_path.lstrip("/").replace("/", os.sep)
    dest = out_dir / rel
    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(data)
    print(f"OK  {remote_path} -> {dest} ({len(data)} bytes, CRC={actual_crc})")
    return dest


def pull_recursive(ser: serial.Serial, fs_type: str, remote_path: str, out_dir: Path) -> int:
    count = 0
    for kind, path, size in list_dir(ser, fs_type, remote_path):
        if kind == "D":
            count += pull_recursive(ser, fs_type, path, out_dir)
        else:
            get_file(ser, fs_type, path, out_dir)
            count += 1
    return count


def main() -> int:
    ap = argparse.ArgumentParser(description="Copy files from Bruce CYD SD/LittleFS over USB-Serial.")
    ap.add_argument("--port", default="COM15", help="Serial port (default: COM15)")
    ap.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    ap.add_argument("--fs", choices=["sd", "littlefs"], default="sd", help="Filesystem (default: sd)")
    ap.add_argument("--list", nargs="?", const="/", metavar="PATH", help="List files in directory")
    ap.add_argument("--get", metavar="REMOTE_PATH", help="Download a single file")
    ap.add_argument("--pull-all", action="store_true", help="Recursively download all files")
    ap.add_argument("--out", default="./usb_backup", help="Output folder (default: ./usb_backup)")
    args = ap.parse_args()

    if args.list is None and not args.get and not args.pull_all:
        args.list = "/"

    out_dir = Path(args.out)
    with serial.Serial(args.port, args.baud, timeout=1.0) as ser:
        time.sleep(0.3)
        if args.list is not None:
            try:
                entries = list_dir(ser, args.fs, args.list)
            except RuntimeError as exc:
                print(f"ERR {args.fs}:{args.list} -> {exc}")
                return 2
            print(f"Listing {args.fs}:{args.list} ({len(entries)} entries):")
            for kind, path, size in entries:
                label = "<DIR>" if kind == "D" else f"{size} B"
                print(f"  [{kind}] {path}\t{label}")
        elif args.get:
            get_file(ser, args.fs, args.get, out_dir)
        elif args.pull_all:
            n = pull_recursive(ser, args.fs, "/", out_dir)
            print(f"Done. Downloaded {n} file(s) into {out_dir.resolve()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
