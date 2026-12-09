"""
Thu du lieu TinyML (buoc A7) tu node chay env `collect`, KHONG can edge-impulse-cli.

Node in moi dong 19 so (10 lan/giay): m0..m8 (nang luong chuyen dong),
s0..s8 (nang luong tinh), tof (mm). Script doc cong COM, ghi ra CSV
dung dinh dang Edge Impulse CSV Wizard doc duoc, ten file "<NHAN>.<thoi_gian>.csv"
de Studio tu lay nhan tu ten file.

Cach dung (dung python trong gateway/.venv vi da co pyserial):
    python tinyml/collect.py --port COM13 --label OCCUPIED
    python tinyml/collect.py --port COM13 --label EMPTY --delay 15

  --delay : so giay cho truoc khi ghi (de ban di ra xa hon 3 m), mac dinh 5
  --secs  : so giay ghi, mac dinh 60
Nho dong Serial Monitor cua PlatformIO truoc: moi cong COM chi 1 chuong trinh dung duoc.
"""
import argparse
import csv
import os
import sys
import time
from datetime import datetime

import serial

LABELS = ("EMPTY", "OCCUPIED", "OBJECT_ONLY")
COLS = [f"m{i}" for i in range(9)] + [f"s{i}" for i in range(9)] + ["tof"]
PERIOD_MS = 100  # node in 10 lan/giay (SAMPLE_PERIOD_MS trong config.h)


def parse(line: bytes):
    """Tra ve list 19 so nguyen, hoac None neu dong hong / dong thong bao."""
    try:
        parts = line.decode("ascii").strip().split(",")
        if len(parts) != len(COLS):
            return None
        return [int(p) for p in parts]
    except (UnicodeDecodeError, ValueError):
        return None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", required=True, help="vd COM13")
    ap.add_argument("--label", required=True, type=str.upper, choices=LABELS)
    ap.add_argument("--secs", type=float, default=60)
    ap.add_argument("--delay", type=float, default=5)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "data"))
    a = ap.parse_args()

    os.makedirs(a.out, exist_ok=True)
    port = serial.serial_for_url(a.port, baudrate=115200, timeout=1)

    for left in range(int(a.delay), 0, -1):
        print(f"Bat dau ghi sau {left} s ...", end="\r", flush=True)
        time.sleep(1)
    port.reset_input_buffer()
    port.readline()  # bo dong dau, co the bi cat giua chung

    rows, bad = [], 0
    target = int(a.secs * 1000 / PERIOD_MS)
    t_end = time.time() + a.secs + 10  # du phong neu node in cham
    print(f"\nDang ghi {a.label} trong {a.secs:.0f} s ({target} dong) ...")
    while len(rows) < target and time.time() < t_end:
        raw = port.readline()
        vals = parse(raw)
        if vals is None:
            if raw.startswith(b"#"):
                print("  node:", raw.decode("ascii", "replace").strip())
            bad += 1
            continue
        rows.append(vals)
        if len(rows) % 50 == 0:
            print(f"  {len(rows)}/{target}  tof={vals[-1]}", flush=True)
    port.close()

    if not rows:
        sys.exit("Khong nhan duoc dong nao: node da nap env `collect` chua? dung cong COM chua?")

    name = f"{a.label}.{datetime.now():%Y%m%d_%H%M%S}.csv"
    path = os.path.join(a.out, name)
    with open(path, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["timestamp"] + COLS)
        for i, v in enumerate(rows):
            w.writerow([i * PERIOD_MS] + v)

    radar_alive = sum(1 for v in rows if any(v[:18])) / len(rows)
    tof_mean = sum(v[-1] for v in rows) / len(rows)
    print(f"Da luu {path}")
    print(f"  {len(rows)} dong, {bad} dong bo qua, radar co so lieu {radar_alive:.0%} so dong, tof trung binh {tof_mean:.0f} mm")
    if radar_alive < 0.5:
        print("  CANH BAO: radar gan nhu toan 0 -> kiem tra radar truoc khi thu tiep, file nay nen xoa")
    if len({v[-1] for v in rows}) <= 2:
        print(f"  CANH BAO: ToF gan nhu khong doi ({rows[0][-1]} mm suot ca file) -> ToF co the bi treo, file nay nen xoa")
    near = sum(1 for v in rows if v[-1] < 400) / len(rows)  # 400 = TOF_OBJECT_MM
    if a.label == "EMPTY" and near > 0.2:
        print(f"  CANH BAO: ghe TRONG ma ToF thay vat gan <400 mm o {near:.0%} so dong -> co gi chan truoc ToF, file nay nen xoa")
    if a.label == "OBJECT_ONLY" and near < 0.8:
        print(f"  CANH BAO: chi {near:.0%} so dong ToF thay do vat <400 mm -> do vat nam ngoai vung ToF nhin, file nay nen xoa")


if __name__ == "__main__":
    main()