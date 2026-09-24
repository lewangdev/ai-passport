#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { MUSE_W = 216, MUSE_H = 228, MUSE_FRAMES = 100, MUSE_FPS = 20 };
typedef struct {
    const uint8_t *palette;
    const uint8_t *frames;
} muse_asset_t;
typedef struct {
    uint32_t position_ms;
    unsigned clip;
    bool paused;
} muse_model_t;
typedef struct { unsigned frame, blend_frame, blend; } muse_sample_t;
bool muse_asset_open(muse_asset_t *asset, const uint8_t *bytes, size_t size);
bool muse_decode(const muse_asset_t *asset, muse_sample_t sample,
                 uint16_t *pixels, size_t count);
void muse_advance(muse_model_t *model, uint32_t elapsed_ms);
void muse_restart(muse_model_t *model);
void muse_next(muse_model_t *model);
muse_sample_t muse_sample(const muse_model_t *model);
const char *muse_clip_name(const muse_model_t *model);
