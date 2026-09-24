#include "muse_model.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv) {
    assert(argc==2);
    FILE *f=fopen(argv[1],"rb"); assert(f);
    fseek(f,0,SEEK_END); size_t size=(size_t)ftell(f); rewind(f);
    uint8_t *data=malloc(size); assert(data);
    assert(fread(data,1,size,f)==size); fclose(f);
    muse_asset_t asset;
    assert(!muse_asset_open(&asset,NULL,0));
    assert(!muse_asset_open(&asset,data,size-1));
    data[0]='X'; assert(!muse_asset_open(&asset,data,size)); data[0]='M';
    assert(muse_asset_open(&asset,data,size));
    uint16_t *pixels=calloc(MUSE_W*MUSE_H+2,2); assert(pixels);
    pixels[0]=0x1234; pixels[MUSE_W*MUSE_H+1]=0x4321;
    muse_model_t m={0};
    assert(muse_sample(&m).frame==0);
    muse_advance(&m,50); assert(muse_sample(&m).frame==1);
    m.paused=true; muse_advance(&m,1000); assert(m.position_ms==50);
    muse_restart(&m); assert(!m.paused && m.position_ms==0);
    muse_advance(&m,5000); assert(muse_sample(&m).frame==99);
    muse_advance(&m,125); assert(muse_sample(&m).blend==127);
    muse_advance(&m,125); assert(muse_sample(&m).frame==0);
    for(unsigned clip=0;clip<3;clip++) {
        for(unsigned t=0;t<10000;t++) {
            muse_advance(&m,37);
            muse_sample_t s=muse_sample(&m);
            assert(s.frame<100 && s.blend_frame<100 && s.blend<=255);
        }
        muse_next(&m);
    }
    assert(m.clip==0);
    muse_advance(&m,UINT32_MAX);
    for(unsigned i=0;i<MUSE_FRAMES;i++) {
        assert(muse_decode(&asset,(muse_sample_t){i,0,0},pixels+1,MUSE_W*MUSE_H));
        assert(pixels[0]==0x1234 && pixels[MUSE_W*MUSE_H+1]==0x4321);
    }
    assert(muse_decode(&asset,(muse_sample_t){99,0,127},pixels+1,MUSE_W*MUSE_H));
    assert(!muse_decode(&asset,(muse_sample_t){100,0,0},pixels+1,MUSE_W*MUSE_H));
    assert(!muse_decode(&asset,(muse_sample_t){0,0,256},pixels+1,MUSE_W*MUSE_H));
    assert(!muse_decode(&asset,(muse_sample_t){0,0,0},pixels+1,1));
    free(pixels); free(data);
    puts("Muse animation: PASS (asset validation, 100 frames, pause, clips, loop, bounds)");
}
