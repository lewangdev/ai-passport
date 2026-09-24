#include "muse_model.h"
#include <string.h>

static const struct { unsigned first, count; const char *name; } clips[] = {
    {0,100,"ALL"}, {0,40,"HELLO"}, {40,60,"DANCE"}
};
enum { CLIP_COUNT = sizeof(clips)/sizeof(clips[0]), JOIN_MS = 250 };
static uint16_t read16(const uint8_t *p) { return p[0] | ((uint16_t)p[1]<<8); }
bool muse_asset_open(muse_asset_t *asset, const uint8_t *bytes, size_t size) {
    if (!asset) return false;
    memset(asset,0,sizeof(*asset));
    if (!bytes || size != 524u + MUSE_W*MUSE_H*MUSE_FRAMES ||
        memcmp(bytes,"MUSE",4) || read16(bytes+4)!=MUSE_W ||
        read16(bytes+6)!=MUSE_H || read16(bytes+8)!=MUSE_FRAMES ||
        read16(bytes+10)!=MUSE_FPS) return false;
    asset->palette=bytes+12; asset->frames=bytes+524;
    return true;
}
static uint16_t mix(uint16_t a,uint16_t b,unsigned t) {
    unsigned r=(((a>>11)* (255-t)+(b>>11)*t)+127)/255;
    unsigned g=((((a>>5)&63)*(255-t)+((b>>5)&63)*t)+127)/255;
    unsigned bl=(((a&31)*(255-t)+(b&31)*t)+127)/255;
    return (uint16_t)((r<<11)|(g<<5)|bl);
}
bool muse_decode(const muse_asset_t *asset,muse_sample_t s,uint16_t *out,size_t count) {
    if (!asset || !asset->frames || !asset->palette || !out ||
        count<MUSE_W*MUSE_H || s.frame>=MUSE_FRAMES ||
        s.blend_frame>=MUSE_FRAMES || s.blend>255) return false;
    uint16_t palette[256];
    for(unsigned i=0;i<256;++i) palette[i]=read16(asset->palette+i*2);
    const uint8_t *a=asset->frames+s.frame*MUSE_W*MUSE_H;
    const uint8_t *b=asset->frames+s.blend_frame*MUSE_W*MUSE_H;
    for(unsigned i=0;i<MUSE_W*MUSE_H;++i)
        out[i]=s.blend ? mix(palette[a[i]],palette[b[i]],s.blend) : palette[a[i]];
    return true;
}
void muse_advance(muse_model_t *m,uint32_t elapsed) {
    if (!m->paused) {
        unsigned duration=clips[m->clip%CLIP_COUNT].count*50+JOIN_MS;
        m->position_ms=(uint32_t)(((uint64_t)m->position_ms+elapsed)%duration);
    }
}
void muse_restart(muse_model_t *m) { m->position_ms=0; m->paused=false; }
void muse_next(muse_model_t *m) { m->clip=(m->clip+1)%CLIP_COUNT; muse_restart(m); }
const char *muse_clip_name(const muse_model_t *m) { return clips[m->clip%CLIP_COUNT].name; }
muse_sample_t muse_sample(const muse_model_t *m) {
    unsigned c=m->clip%CLIP_COUNT, length=clips[c].count*50;
    unsigned pos=m->position_ms%(length+JOIN_MS);
    muse_sample_t s={clips[c].first+pos/50,clips[c].first,0};
    if(pos>=length) {
        s.frame=clips[c].first+clips[c].count-1;
        s.blend=(pos-length)*255/JOIN_MS;
    }
    return s;
}
