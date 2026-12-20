"""Tu do thoi gian doi trang thai cua Seat-01 (Bang 4.1 hang 6, 7). Khong can bam dong ho.

Can firmware build tu env node1_measure (co -D MEASURE_LATENCY): node in them
  # TOF CLEAR ms=...   khi ToF vua thay ghe trong (>= TOF_OBJECT_MM)
  # TOF NEAR ms=...    khi ToF vua thay co vat/nguoi
  # STATE A -> B ms=...
Thoi gian 1 lan = ms cua "STATE ... -> EMPTY" tru ms cua lan "TOF CLEAR" cuoi cung truoc do,
tuc la tu luc ToF thay ghe trong (nguoi dung day / balo duoc nhac len) den luc node bao EMPTY.

Chay (dong moi Serial Monitor dang mo cong cua Seat-01 truoc):
  python measure_state.py COM5 person_leaves 5
  python measure_state.py COM5 object_removed 5
Ket qua noi them vao docs/measurements/state_change.csv; log tho ghi vao seat01_raw.log
(khong commit file log). Ctrl+C de dung som.
"""
import csv
import os
import re
import sys
import time

import serial

PORT, CASE, RUNS = sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 5
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "state_change.csv")
RAW = "seat01_raw.log"

MIN_NEAR_MS = 3000          # ToF phai thay nguoi/do it nhat 3 s thi moc CLEAR moi duoc tinh
RE_TOF = re.compile(r"# TOF (CLEAR|NEAR) ms=(\d+)")
RE_STATE = re.compile(r"# STATE (\w+) -> (\w+) ms=(\d+)")
HINT = {
    "person_leaves": "Ngoi yen den khi thay STATE -> OCCUPIED, ngoi them ~10 s, roi dung day di xa > 2 m.",
    "object_removed": "Dat balo, di xa, cho STATE -> OBJECT_ONLY them ~10 s, roi nhac balo len va mang di xa ngay.",
}


def next_run_no():
    if not os.path.exists(OUT):
        return 1
    with open(OUT, encoding="utf-8") as f:
        return 1 + sum(1 for r in csv.DictReader(f) if r["case"] == CASE)


def main():
    new_file = not os.path.exists(OUT)
    out = open(OUT, "a", newline="", encoding="utf-8")
    w = csv.writer(out)
    if new_file:
        w.writerow(["case", "run", "seconds", "from_state", "note"])
    raw = open(RAW, "a", encoding="utf-8")
    ser = serial.Serial(PORT, 115200, timeout=0.2)
    print(f"Mo {PORT}. Cho node khoi dong ~15 s. {HINT.get(CASE, '')}")

    run = next_run_no()
    done = 0
    last_clear = None
    near_since = None        # ms cua lan TOF NEAR gan nhat
    buf = b""
    try:
        while done < RUNS:
            buf += ser.read(ser.in_waiting or 1)
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                text = line.decode("utf-8", "replace").strip()
                raw.write(f"{time.strftime('%H:%M:%S')} {text}\n")
                m = RE_TOF.search(text)
                if m:
                    t = int(m.group(2))
                    if near_since is not None and t < near_since:
                        near_since = None   # node vua khoi dong lai, millis() dem lai tu 0
                    if m.group(1) == "NEAR":
                        near_since = t
                    elif near_since is None or t - near_since >= MIN_NEAR_MS:
                        last_clear = t      # ToF thay nguoi/do >= 3 s roi moi trong: moc that
                    # NEAR ngan hon 3 s roi CLEAR = nhay so, bo qua
                    continue
                m = RE_STATE.search(text)
                if not m:
                    continue
                src, dst, ms = m.group(1), m.group(2), int(m.group(3))
                print(f"  {text}")
                if dst != "EMPTY":
                    continue
                if last_clear is None or ms < last_clear:
                    print("  -> BO QUA lan nay: ToF khong thay nguoi/do tren ghe (tof >= 400 mm luc ngoi?). "
                          "Ngoi sat vao vung cam bien ToF roi lam lai.")
                    continue
                sec = (ms - last_clear) / 1000.0
                note = "qua OCCUPIED" if CASE == "object_removed" and src == "OCCUPIED" else ""
                w.writerow([CASE, run, f"{sec:.1f}", src, note])
                out.flush()
                print(f"LAN {run}: {sec:.1f} s ({src} -> EMPTY) {note}")
                run += 1
                done += 1
                last_clear = None
                if done < RUNS:
                    print(f"Lan tiep theo. {HINT.get(CASE, '')}")
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()
        out.close()
        raw.close()
        print(f"Xong {done} lan, ghi vao {OUT}")


if __name__ == "__main__":
    main()