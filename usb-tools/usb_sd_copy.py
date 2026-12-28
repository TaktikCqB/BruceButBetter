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

SKIP_DIRS = {"system volume information"}
LARGE_FILE_THRESHOLD = 512 * 1024
PROGRESS_MIN_BYTES = 32 * 1024
APPROX_BYTES_PER_SEC = 8400.0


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


def format_size(num_bytes: int) -> str:
    if num_bytes < 1024:
        return f"{num_bytes} B"
    if num_bytes < 1024 * 1024:
        return f"{num_bytes / 1024:.1f} KB"
    return f"{num_bytes / (1024 * 1024):.2f} MB"


def format_duration(seconds: float) -> str:
    total = max(0, int(round(seconds)))
    h, rem = divmod(total, 3600)
    m, s = divmod(rem, 60)
    if h > 0:
        return f"{h}h {m}m {s}s"
    if m > 0:
        return f"{m}m {s}s"
    return f"{s}s"


def parse_exclude_exts(raw: str) -> set[str]:
    exts = set()
    if not raw:
        return exts
    for item in raw.split(","):
        ext = item.strip().lower()
        if not ext:
            continue
        if not ext.startswith("."):
            ext = "." + ext
        exts.add(ext)
    return exts


def is_skipped_dir(remote_path: str) -> bool:
    name = remote_path.rstrip("/").rsplit("/", 1)[-1].lower()
    return name in SKIP_DIRS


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


def get_file(
    ser: serial.Serial,
    fs_type: str,
    remote_path: str,
    out_dir: Path,
    prefix: str = "",
    skip_existing: bool = False,
    expected_hint_size: int | None = None,
) -> tuple[Path, bool]:
    if not remote_path.startswith("/"):
        remote_path = "/" + remote_path
    rel = remote_path.lstrip("/").replace("/", os.sep)
    dest = out_dir / rel

    if skip_existing and expected_hint_size is not None and dest.exists():
        if dest.stat().st_size == expected_hint_size:
            print(f"{prefix}SKIP {remote_path} (already exists, {format_size(expected_hint_size)})", flush=True)
            return dest, False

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

    if expected_size >= PROGRESS_MIN_BYTES:
        eta = expected_size / APPROX_BYTES_PER_SEC
        print(
            f"{prefix}GET  {remote_path} ({format_size(expected_size)}, ~{format_duration(eta)})",
            flush=True,
        )

    chunks = []
    approx_decoded = 0
    start_ts = time.time()
    last_report_ts = start_ts

    while True:
        line = read_line(ser, 30.0)
        if line.startswith("<<<USB_FILE_END>>>"):
            end_parts = line.split()
            if len(end_parts) > 1:
                expected_crc = end_parts[1].strip().upper()
            break
        if line:
            chunks.append(line)
            approx_decoded += (len(line) * 3) // 4
            if expected_size >= PROGRESS_MIN_BYTES:
                now = time.time()
                if now - last_report_ts >= 0.5:
                    shown = min(approx_decoded, expected_size)
                    pct = (shown * 100.0 / expected_size) if expected_size > 0 else 100.0
                    elapsed = max(now - start_ts, 0.001)
                    rate_kbs = (shown / 1024.0) / elapsed
                    print(
                        f"  ... {remote_path}  {pct:5.1f}% ({shown / 1024:.0f}/{expected_size / 1024:.0f} KB, {rate_kbs:.1f} KB/s)",
                        flush=True,
                    )
                    last_report_ts = now

    data = base64.b64decode("".join(chunks))
    if len(data) != expected_size:
        raise RuntimeError(f"Size mismatch for {remote_path}: got {len(data)}, expected {expected_size}")
    actual_crc = f"{zlib.crc32(data) & 0xFFFFFFFF:08X}"
    if expected_crc and actual_crc != expected_crc:
        raise RuntimeError(f"CRC32 mismatch for {remote_path}: {actual_crc} != {expected_crc}")

    dest.parent.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(data)
    print(f"{prefix}OK   {remote_path} -> {dest} ({len(data)} bytes, CRC={actual_crc})", flush=True)
    return dest, True


def collect_files(
    ser: serial.Serial,
    fs_type: str,
    remote_path: str,
    exclude_exts: set[str],
    files: list[tuple[str, int]],
    skipped_dirs: list[str],
    skipped_files: list[tuple[str, int]],
) -> None:
    for kind, path, size in list_dir(ser, fs_type, remote_path):
        if kind == "D":
            if is_skipped_dir(path):
                skipped_dirs.append(path)
                continue
            collect_files(ser, fs_type, path, exclude_exts, files, skipped_dirs, skipped_files)
        else:
            ext = Path(path).suffix.lower()
            if ext in exclude_exts:
                skipped_files.append((path, size))
                continue
            files.append((path, size))


def pull_recursive(
    ser: serial.Serial,
    fs_type: str,
    remote_path: str,
    out_dir: Path,
    exclude_exts: set[str] | None = None,
    skip_existing: bool = False,
) -> int:
    excl = exclude_exts or set()
    files: list[tuple[str, int]] = []
    skipped_dirs: list[str] = []
    skipped_files: list[tuple[str, int]] = []

    print(f"Scanning {fs_type}:{remote_path} ...", flush=True)
    collect_files(ser, fs_type, remote_path, excl, files, skipped_dirs, skipped_files)

    for d in skipped_dirs:
        print(f"SKIP DIR  {d}", flush=True)
    if skipped_files:
        skip_bytes = sum(sz for _, sz in skipped_files)
        print(
            f"Skipping {len(skipped_files)} file(s) ({format_size(skip_bytes)}) matching {', '.join(sorted(excl))}",
            flush=True,
        )

    # Download smaller configs/logs first, very large files (>=512 KB) last.
    files.sort(key=lambda item: (1 if item[1] >= LARGE_FILE_THRESHOLD else 0, item[1], item[0].lower()))

    total_files = len(files)
    total_bytes = sum(sz for _, sz in files)
    if total_bytes > LARGE_FILE_THRESHOLD:
        eta_str = format_duration(total_bytes / APPROX_BYTES_PER_SEC)
        print(
            f"Found {total_files} file(s), {format_size(total_bytes)} total (estimated ~{eta_str} at 115200 baud).",
            flush=True,
        )
    else:
        print(f"Found {total_files} file(s), {format_size(total_bytes)} total.", flush=True)

    downloaded = 0
    for idx, (path, size) in enumerate(files, 1):
        prefix = f"[{idx}/{total_files}] "
        _, did_download = get_file(
            ser,
            fs_type,
            path,
            out_dir,
            prefix=prefix,
            skip_existing=skip_existing,
            expected_hint_size=size,
        )
        if did_download:
            downloaded += 1
    return downloaded


def main() -> int:
    ap = argparse.ArgumentParser(description="Copy files from Bruce CYD SD/LittleFS over USB-Serial.")
    ap.add_argument("--port", default="COM15", help="Serial port (default: COM15)")
    ap.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    ap.add_argument("--fs", choices=["sd", "littlefs"], default="sd", help="Filesystem (default: sd)")
    ap.add_argument("--list", nargs="?", const="/", metavar="PATH", help="List files in directory")
    ap.add_argument("--get", metavar="REMOTE_PATH", help="Download a single file")
    ap.add_argument("--pull-all", action="store_true", help="Recursively download all files")
    ap.add_argument(
        "--exclude-ext",
        default="",
        help="Comma-separated extensions to skip in --pull-all (e.g. .bin,.img)",
    )
    ap.add_argument(
        "--skip-existing",
        action="store_true",
        help="Skip files that already exist locally with the exact expected size",
    )
    ap.add_argument("--out", default="./usb_backup", help="Output folder (default: ./usb_backup)")
    args = ap.parse_args()

    if args.list is None and not args.get and not args.pull_all:
        args.list = "/"

    out_dir = Path(args.out)
    exclude_exts = parse_exclude_exts(args.exclude_ext)

    with serial.Serial(args.port, args.baud, timeout=1.0) as ser:
        time.sleep(0.3)
        if args.list is not None:
            try:
                entries = list_dir(ser, args.fs, args.list)
            except RuntimeError as exc:
                print(f"ERR {args.fs}:{args.list} -> {exc}", flush=True)
                return 2
            print(f"Listing {args.fs}:{args.list} ({len(entries)} entries):", flush=True)
            for kind, path, size in entries:
                label = "<DIR>" if kind == "D" else f"{size} B"
                print(f"  [{kind}] {path}\t{label}", flush=True)
        elif args.get:
            get_file(ser, args.fs, args.get, out_dir, skip_existing=args.skip_existing)
        elif args.pull_all:
            n = pull_recursive(
                ser,
                args.fs,
                "/",
                out_dir,
                exclude_exts=exclude_exts,
                skip_existing=args.skip_existing,
            )
            print(f"Done. Downloaded {n} file(s) into {out_dir.resolve()}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
