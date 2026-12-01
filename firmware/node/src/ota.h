// ota.h - Cap nhat firmware tu xa qua CoreIOT (buoc A6, T14).
//
// Luong:  CoreIOT --RPC enterOta--> gateway --Serial--> bridge --ESP-NOW CMD_OTA--> node
//         node: tat ESP-NOW -> vao WiFi -> hoi CoreIOT (HTTP, token cua ghe) firmware nao duoc gan
//               -> tai ve, kiem checksum, ghi vao phan vung OTA -> khoi dong lai
//         sau khi khoi dong: bao fw_state = UPDATED roi quay ve ESP-NOW.
#pragma once

// Goi o dau setup(), TRUOC linkBegin(): neu vua cap nhat xong thi vao WiFi bao UPDATED len CoreIOT.
void otaOnBoot();

// Chay OTA. Ham nay KHONG tro ve: luon khoi dong lai o cuoi (thanh cong hay loi),
// de node quay lai che do ESP-NOW tren kenh 1.
void otaRun();
