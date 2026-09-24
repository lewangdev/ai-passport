#include "muse_model.h"
#include "bsp_display.h"
#include "bsp_button.h"
#include "bsp_battery.h"
#include "bsp_i2c.h"
#include "bsp_pins.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "src/misc/cache/instance/lv_image_cache.h"
#include <stdlib.h>

extern const uint8_t muse_start[] asm("_binary_animation_muse_start");
extern const uint8_t muse_end[] asm("_binary_animation_muse_end");
static const char *TAG="muse";
static QueueHandle_t keys;
static lv_obj_t *portrait, *status, *battery, *tip;
static uint16_t *pixels;
static lv_image_dsc_t image;

static void on_key(bsp_btn_t btn,bsp_btn_ev_t event,void *user) {
    (void)user;
    if(event==BSP_BTN_PRESS && keys) (void)xQueueSend(keys,&btn,0);
}
/* Called only under the LVGL lock. No demo UI is instantiated. */
static void create_ui(void) {
    lv_obj_t *screen=lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen,lv_color_black(),0);
    lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_text_font(screen,&lv_font_montserrat_14,0);
    lv_obj_set_style_text_color(screen,lv_color_hex(0xDBC9AF),0);
    lv_obj_t *title=lv_label_create(screen);
    lv_label_set_text(title,"MUSE");
    lv_obj_set_style_text_letter_space(title,3,0);
    lv_obj_set_pos(title,22,18);
    battery=lv_label_create(screen);
    lv_label_set_text(battery,LV_SYMBOL_BATTERY_EMPTY " ?");
    lv_obj_align(battery,LV_ALIGN_TOP_RIGHT,-22,18);
    image.header.magic=LV_IMAGE_HEADER_MAGIC;
    image.header.cf=LV_COLOR_FORMAT_RGB565;
    image.header.w=MUSE_W; image.header.h=MUSE_H;
    image.header.stride=MUSE_W*2;
    image.data_size=MUSE_W*MUSE_H*2; image.data=(const uint8_t *)pixels;
    portrait=lv_image_create(screen);
    lv_image_set_src(portrait,&image);
    lv_obj_set_pos(portrait,(BSP_LCD_W-MUSE_W)/2,43);
    status=lv_label_create(screen);
    lv_label_set_text(status,LV_SYMBOL_PLAY "  ALL");
    lv_obj_align(status,LV_ALIGN_BOTTOM_MID,0,-28);
    tip=lv_label_create(screen);
    lv_label_set_text(tip,LV_SYMBOL_UP " REPLAY   " LV_SYMBOL_OK " PAUSE   " LV_SYMBOL_DOWN " CLIP");
    lv_obj_set_style_text_color(tip,lv_color_hex(0x8C8172),0);
    lv_obj_align(tip,LV_ALIGN_BOTTOM_MID,0,-10);
    lv_screen_load(screen);
}

void app_main(void) {
    muse_asset_t asset;
    if(!muse_asset_open(&asset,muse_start,(size_t)(muse_end-muse_start))) {
        ESP_LOGE(TAG,"Invalid animation asset"); return;
    }
    pixels=heap_caps_malloc(MUSE_W*MUSE_H*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    if(!pixels) { ESP_LOGE(TAG,"No memory for portrait"); return; }
    muse_model_t model={0};
    (void)muse_decode(&asset,muse_sample(&model),pixels,MUSE_W*MUSE_H);
    if(bsp_display_init()!=ESP_OK || !bsp_lvgl_init()) {
        free(pixels); pixels=NULL; ESP_LOGE(TAG,"Display unavailable"); return;
    }
    if(!bsp_lvgl_lock(1000)) { free(pixels); pixels=NULL; return; }
    create_ui();
    bsp_lvgl_unlock();
    bsp_display_backlight(80);
    keys=xQueueCreate(8,sizeof(bsp_btn_t));
    bool input_ok=keys && bsp_button_init(on_key,NULL)==ESP_OK;
    if(!input_ok) ESP_LOGW(TAG,"Buttons unavailable; automatic playback continues");
    bool battery_ok=bsp_i2c_init()==ESP_OK && bsp_battery_init()==ESP_OK;
    int64_t last=esp_timer_get_time()/1000, last_draw=last;
    int64_t battery_due=0, help_until=last+7000;
    int soc=-1, shown_soc=-2;
    ESP_LOGI(TAG,"Ready: 100 frames, 20fps target, free heap %lu, largest %lu",
             (unsigned long)esp_get_free_heap_size(),
             (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    for(;;) {
        int64_t now=esp_timer_get_time()/1000;
        muse_advance(&model,(uint32_t)(now-last)); last=now;
        bool changed=false;
        bsp_btn_t btn;
        while(keys && xQueueReceive(keys,&btn,0)==pdTRUE) {
            if(btn==BSP_BTN_OK) model.paused=!model.paused;
            else if(btn==BSP_BTN_UP) muse_restart(&model);
            else if(btn==BSP_BTN_DOWN) muse_next(&model);
            help_until=now+7000; changed=true;
        }
        // I2C is outside both LVGL and button callbacks.
        if(now>=battery_due) {
            soc=battery_ok?bsp_battery_soc():-1; battery_due=now+10000;
        }
        if(bsp_lvgl_lock(100)) {
            if(changed || (!model.paused && now-last_draw>=50)) {
                (void)muse_decode(&asset,muse_sample(&model),pixels,MUSE_W*MUSE_H);
                lv_image_cache_drop(&image);
                lv_obj_invalidate(portrait);
                last_draw=now;
            }
            if(changed) {
                lv_label_set_text_fmt(status,"%s  %s",model.paused?LV_SYMBOL_PAUSE:LV_SYMBOL_PLAY,
                                      muse_clip_name(&model));
                lv_obj_align(status,LV_ALIGN_BOTTOM_MID,0,-28);
            }
            if(now<help_until || model.paused) lv_obj_remove_flag(tip,LV_OBJ_FLAG_HIDDEN);
            else lv_obj_add_flag(tip,LV_OBJ_FLAG_HIDDEN);
            if(!input_ok) lv_label_set_text(tip,"AUTO PLAY / NO BUTTONS");
            if(soc!=shown_soc) {
                const char *icon=soc<0?LV_SYMBOL_BATTERY_EMPTY:soc<15?LV_SYMBOL_BATTERY_EMPTY:
                    soc<40?LV_SYMBOL_BATTERY_1:soc<65?LV_SYMBOL_BATTERY_2:
                    soc<90?LV_SYMBOL_BATTERY_3:LV_SYMBOL_BATTERY_FULL;
                lv_label_set_text_fmt(battery,"%s%s",icon,soc<0?" ?":"");
                lv_obj_align(battery,LV_ALIGN_TOP_RIGHT,-22,18); shown_soc=soc;
            }
            bsp_lvgl_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
