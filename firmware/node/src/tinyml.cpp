// tinyml.cpp - Chay model TinyML (Edge Impulse, Flatten + mang Dense, int8) tren node ghe.
#include "tinyml.h"

#if defined(USE_TINYML)

#include <library-seat_inferencing.h>
#include <string.h>

// 6 truc: m0, m1, m2, s2, s3, tof. Neu doi Impulse tren Edge Impulse thi file nay phai doi theo.
static_assert(EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME == 6, "Impulse phai co dung 6 truc: m0 m1 m2 s2 s3 tof");
static_assert(EI_CLASSIFIER_FREQUENCY == 10, "Impulse phai chay 10 Hz");

static const size_t AXES = EI_CLASSIFIER_RAW_SAMPLES_PER_FRAME;
static const size_t WINDOW = EI_CLASSIFIER_RAW_SAMPLE_COUNT;  // so mau trong 1 cua so (20 = 2 giay)

// Cua so truot, xep xen ke: [m0 m1 m2 s2 s3 tof] cua mau 0, roi mau 1, ... (dung dinh dang Edge Impulse)
static float window[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];
static size_t filled = 0;

static int getData(size_t offset, size_t length, float *out) {
  memcpy(out, window + offset, length * sizeof(float));
  return 0;
}

void tinymlPush(float m0, float m1, float m2, float s2, float s3, float tof) {
  // day mau cu nhat ra khoi dau, them mau moi vao cuoi
  memmove(window, window + AXES, (WINDOW - 1) * AXES * sizeof(float));
  float *last = window + (WINDOW - 1) * AXES;
  last[0] = m0;
  last[1] = m1;
  last[2] = m2;
  last[3] = s2;
  last[4] = s3;
  last[5] = tof;
  if (filled < WINDOW) filled++;
}

bool tinymlReady() { return filled >= WINDOW; }

bool tinymlClassify(TinyResult &out) {
  if (!tinymlReady()) return false;

  signal_t signal;
  signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
  signal.get_data = &getData;

  ei_impulse_result_t result = {};
  EI_IMPULSE_ERROR err = run_classifier(&signal, &result, false);
  if (err != EI_IMPULSE_OK) {
    Serial.printf("# [AI] run_classifier loi %d\n", (int)err);
    return false;
  }

  out.p[0] = out.p[1] = out.p[2] = 0;
  int best = -1;
  float bestV = -1;
  for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    const char *name = result.classification[i].label;
    float v = result.classification[i].value;
    int idx = -1;  // tra theo ten, khong dua vao thu tu, de khong lech neu Edge Impulse doi thu tu
    if (strcmp(name, "EMPTY") == 0) idx = TINY_EMPTY;
    else if (strcmp(name, "OBJECT_ONLY") == 0) idx = TINY_OBJECT_ONLY;
    else if (strcmp(name, "OCCUPIED") == 0) idx = TINY_OCCUPIED;
    if (idx < 0) continue;
    out.p[idx] = v;
    if (v > bestV) {
      bestV = v;
      best = idx;
    }
  }
  if (best < 0) return false;
  out.cls = (TinyClass)best;
  out.conf = (uint8_t)(bestV * 100.0f + 0.5f);
  out.dspUs = result.timing.dsp_us;
  out.nnUs = result.timing.classification_us;
  return true;
}

#endif  // USE_TINYML
