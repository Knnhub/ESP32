#ifndef LV_CONF_H
#define LV_CONF_H

#include <Arduino.h>

// Enable LVGL logging
#define LV_USE_LOG 1
#define LV_LOG_PRINTF Serial.printf

// Memory settings
#define LV_MEM_CUSTOM 1
#define LV_MEM_CUSTOM_INCLUDE <stdlib.h>
#define LV_MEM_CUSTOM_ALLOC malloc
#define LV_MEM_CUSTOM_FREE free
#define LV_MEM_CUSTOM_REALLOC realloc

// Set screen resolution
#define LV_HOR_RES_MAX 320
#define LV_VER_RES_MAX 240
#define LV_COLOR_DEPTH 16

#endif