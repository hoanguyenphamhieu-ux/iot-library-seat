"""Bang 4.1 hang 1: do tre tu luc gateway gui telemetry den luc doc duoc tren CoreIOT.

ts cua moi ban tin la gio gateway gan khi gui (gateway/tb_client.py, now_ms()). Script chay tren
CUNG may voi gateway nen chung dong ho. Moi khi thay ts moi cua key `state`:
  upper_ms = luc nhan ve response - ts       (can tren: co ca thoi gian goi REST)
  lower_ms = luc gui request truoc do - ts   (can duoi, am thi lay 0)
  mid_ms   = trung binh hai can
Khong do doan node -> bridge -> gateway (khong co dong ho chung).

Chay khi gateway dang chay va co mang (KHONG chay luc mat mang: ban tin gui bu giu ts cu):
  python e2e_latency.py              (mac dinh Seat-01, 20 mau)
  python e2e_latency.py Seat-02 30
Hoi tai khoan CoreIOT luc chay, khong ghi vao file. Neu dang nhap bang mat khau bi 401
(vd tai khoan dang nhap bang Google): tren CoreIOT vao Profile > Copy JWT token, roi
  $env:COREIOT_JWT = "<dan vao day>"     (KHONG dan token vao chat hay file) Ket qua noi them vao e2e_latency.csv.
"""
import csv
import getpass
import json
import os
import sys
import time
import urllib.error
import urllib.request

HOST = os.environ.get("COREIOT_HOST", "https://app.coreiot.io")
SEAT = sys.argv[1] if len(sys.argv) > 1 else "Seat-01"
N = int(sys.argv[2]) if len(sys.argv) > 2 else 20
POLL_S = 0.2
MAX_AGE_MS = 15000          # ts cu hon the nay (gia tri co san, ban tin gui bu) thi bo qua
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "e2e_latency.csv")


def call(path, token=None, body=None):
    req = urllib.request.Request(HOST + path, method="POST" if body is not None else "GET")
    req.add_header("Content-Type", "application/json")
    if token:
        req.add_header("X-Authorization", "Bearer " + token)
    data = json.dumps(body).encode() if body is not None else None
    with urllib.request.urlopen(req, data=data, timeout=10) as r:
        return json.loads(r.read())


def now_ms():
    return int(time.time() * 1000)


def main():
    token = os.environ.get("COREIOT_JWT", "").strip()
    if token.lower().startswith("bearer "):
        token = token[7:]
    user = None
    if not token:
        user = os.environ.get("COREIOT_USER") or input("Email CoreIOT: ")
        token = call("/api/auth/login", body={"username": user, "password": getpass.getpass("Mat khau: ")})["token"]
    try:
        dev_id = call(f"/api/tenant/devices?deviceName={SEAT}", token)["id"]["id"]
    except urllib.error.HTTPError:
        dev_id = input(f"Khong tu tim duoc {SEAT}. Dan device Id (Devices > {SEAT} > Copy device Id): ").strip()
    print(f"{SEAT} = {dev_id}. Poll moi {POLL_S} s, can {N} mau.")

    new_file = not os.path.exists(OUT)
    f = open(OUT, "a", newline="", encoding="utf-8")
    w = csv.writer(f)
    if new_file:
        w.writerow(["time", "seat", "ts", "lower_ms", "upper_ms", "mid_ms"])

    path = f"/api/plugins/telemetry/DEVICE/{dev_id}/values/timeseries?keys=state"
    last_ts, prev_send, got = None, None, 0
    try:
        while got < N:
            send = now_ms()
            try:
                res = call(path, token)
            except urllib.error.HTTPError as e:
                if e.code == 401 and user is None:
                    print("JWT het han: tren CoreIOT bam Copy JWT token lai, dat lai $env:COREIOT_JWT roi chay lai.")
                    break
                if e.code == 401:   # token het han
                    token = call("/api/auth/login", body={"username": user, "password": getpass.getpass("Dang nhap lai, mat khau: ")})["token"]
                else:
                    print("Loi HTTP", e.code, "- cho 2 s")
                    time.sleep(2)
                prev_send = None
                continue
            recv = now_ms()
            vals = res.get("state") or []
            if vals:
                ts = int(vals[0]["ts"])
                if last_ts is not None and ts != last_ts and recv < ts:
                    print("Canh bao: ts nam o tuong lai, dong ho may lech? Bo qua mau nay.")
                elif last_ts is not None and ts != last_ts and prev_send is not None and recv - ts <= MAX_AGE_MS:
                    lower = max(0, prev_send - ts)
                    upper = recv - ts
                    mid = (lower + upper) / 2
                    w.writerow([time.strftime("%Y-%m-%d %H:%M:%S"), SEAT, ts, lower, upper, mid])
                    f.flush()
                    got += 1
                    print(f"{got:>3}/{N}: {lower}..{upper} ms (giua {mid:.0f})")
                last_ts = ts
            prev_send = send
            time.sleep(max(0, POLL_S - (now_ms() - send) / 1000))
    except KeyboardInterrupt:
        pass
    finally:
        f.close()
        print(f"Xong {got} mau, ghi vao {OUT}")


if __name__ == "__main__":
    main()