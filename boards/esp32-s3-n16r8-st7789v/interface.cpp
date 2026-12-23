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
extern CYD28_TouchR touch; // defined by hal/inputs/touch.cpp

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
    cfg.pullup = true;      // button wired to GND, uses internal pull-up
    cfg.activeHigh = false; // pressed reads LOW
    return cfg;
}
#endif

void _setup_gpio() {
    bruceConfigPins.rotation = 1;
    bruceConfigPins.badusb_bus = {(gpio_num_t)-1, (gpio_num_t)-1};
    bruceConfigPins.SDCARD_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)-1
    }; // sck, miso, mosi, cs

    // Generic/outer SPI bus, used by drivers with no dedicated bus (shares TFT SPI)
    bruceConfigPins.outer_bus = {(gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)-1};

    // PN532 over I2C (NFC)
    bruceConfigPins.i2c_bus = {(gpio_num_t)8, (gpio_num_t)9}; // sda, scl
    bruceConfigPins.rfidModule = PN532_I2C_MODULE;

    // CC1101 and NRF24 share the same physical SPI pins + CS: only one module
    // is physically installed at a time, swapped by hand on the breadboard.
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)4, (gpio_num_t)-1, (gpio_num_t)-1
    }; // sck, miso, mosi, cs, gdo0, gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)21, (gpio_num_t)38, (gpio_num_t)18, (gpio_num_t)4, (gpio_num_t)5
    }; // sck, miso, mosi, cs, ce

    // IR receiver + transmitter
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
#ifdef HAS_TOUCH
    // Touch is on its own dedicated SPI pins (40/41/42/43/44), not sharing the
    // display's SPI bus, so this must bit-bang its own bus: third arg = false.
    if (!hal_touch_init(touchCfg(), 0, false)) {
        Serial.println("Touchscreen initialization failed!");
    }
#endif
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
#ifdef HAS_TOUCH
    static unsigned long lastTouch = 0;
    if (millis() - lastTouch > 200 || LongPress) {
        BruceTouchPoint t;
        if (hal_touch_read(touchCfg(), t)) {
            lastTouch = millis();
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
