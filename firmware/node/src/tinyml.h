// tinyml.h - Boc model Edge Impulse (thu vien library-seat_inferencing) cho node ghe.
// Chi duoc bien dich khi build flag USE_TINYML co mat (env node1). Cac env khac thi
// ham o day khong ton tai, main.cpp cung khong goi chung.
#pragma once
#include <Arduino.h>

#if defined(USE_TINYML)

enum TinyClass : uint8_t { TINY_EMPTY = 0, TINY_OBJECT_ONLY = 1, TINY_OCCUPIED = 2 };

struct TinyResult {
  TinyClass cls;       // lop co xac suat cao nhat
  uint8_t conf;        // 0..100, xac suat cua lop do
  float p[3];          // xac suat tung lop, theo thu tu EMPTY, OBJECT_ONLY, OCCUPIED
  uint32_t dspUs;      // thoi gian Flatten (micro giay)
  uint32_t nnUs;       // thoi gian mang no-ron (micro giay)
};

// Dua 1 mau moi vao cua so truot (goi dung 10 Hz, SAMPLE_PERIOD_MS).
// Thu tu truc PHAI la: m0, m1, m2, s2, s3, tof (khop Impulse tren Edge Impulse).
void tinymlPush(float m0, float m1, float m2, float s2, float s3, float tof);

// true khi cua so da du so mau (2 giay) de phan loai.
bool tinymlReady();

// Chay model tren cua so hien tai. Tra ve false neu chua du mau hoac model bao loi.
bool tinymlClassify(TinyResult &out);

#endif  // USE_TINYML
