#include "CYD28_TouchscreenR.h"
#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include "hal/inputs/touch.h"
#include <Arduino.h>
#include <interface.h>

#ifdef HAS_TOUCH
extern CYD28_TouchR touch;

static DeviceTouch touchCfg() {
    DeviceTouch cfg;
    const bool swapXY[4] = {true, false, true, false};
    const bool mirrorX[4] = {false, false, true, true};
    const bool mirrorY[4] = {false, true, true, false};
    for (int i = 0; i < 4; i++) {
        cfg.SwapXY[i] = swapXY[i];
        cfg.MirrorX[i] = mirrorX[i];
        cfg.MirrorY[i] = mirrorY[i];
    }
    return cfg;
}
#endif

#ifdef SELECT_BTN
static DeviceButtons buttonsCfg() {
    DeviceButtons cfg;
    cfg.btn1 = SELECT_BTN;
    cfg.pullup = true;
    cfg.activeHigh = false;
    return cfg;
}
#endif

void _setup_gpio() {
    bruceConfigPins.rotation = 1;
    bruceConfigPins.badusb_bus = {(gpio_num_t)-1, (gpio_num_t)-1};
    bruceConfigPins.SDCARD_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)-1
    };
    bruceConfigPins.outer_bus = {(gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)-1};
    bruceConfigPins.i2c_bus = {(gpio_num_t)8, (gpio_num_t)9};
    bruceConfigPins.rfidModule = PN532_I2C_MODULE;
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)4, (gpio_num_t)-1, (gpio_num_t)-1
    };
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)4, (gpio_num_t)5
    };
    bruceConfigPins.irRx = 6;
    bruceConfigPins.irTx = 7;

#ifdef HAS_TOUCH
    pinMode(XPT2046_SPI_CONFIG_CS_GPIO_NUM, OUTPUT);
    digitalWrite(XPT2046_SPI_CONFIG_CS_GPIO_NUM, HIGH);
#endif

#ifdef SELECT_BTN
    hal_buttons_init(buttonsCfg(), 1);
#endif
}

void _post_setup_gpio() {
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
    Serial.println("post_setup_gpio: brightness done");
#ifdef HAS_TOUCH
    if (!hal_touch_init(touchCfg(), 0, false)) {
        Serial.println("Touchscreen initialization failed!");
    } else {
        Serial.println("Touchscreen initialized OK");
    }
#endif
    Serial.println("post_setup_gpio: done");
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
    static unsigned long lastIH = 0;
    if (millis() - lastIH > 500) {
        lastIH = millis();
        Serial.println("IH alive");
    }

#ifdef HAS_TOUCH
    static unsigned long lastTouch = 0;
    if (millis() - lastTouch > 200 || LongPress) {
        BruceTouchPoint t;
        if (hal_touch_read(touchCfg(), t)) {
            lastTouch = millis();
            Serial.printf("touch x=%d y=%d\n", t.x, t.y);
            hal_touch_apply(t);
        }
    }
#endif

#ifdef SELECT_BTN
    hal_buttons_poll_1(buttonsCfg());
#endif
}

void powerOff() {}

void checkReboot() {}
