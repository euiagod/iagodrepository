// LVGL no simulador. No painel, as mesmas opções vêm do firmware/sdkconfig.defaults.
#ifndef LV_CONF_H
#define LV_CONF_H
#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_RGB565
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CLIB
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB
#define LV_DEF_REFR_PERIOD 16
#define LV_USE_LOG 0
#define LV_USE_QRCODE 1
#define LV_USE_TJPGD 1
#define LV_TXT_ENC LV_TXT_ENC_UTF8
#define LV_FONT_MONTSERRAT_14 0
#define LV_FONT_DEFAULT &fonte_18
#define LV_FONT_CUSTOM_DECLARE LV_FONT_DECLARE(fonte_18)
#define LV_GRADIENT_MAX_STOPS 8  // o trilho de cores
#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0
#endif
