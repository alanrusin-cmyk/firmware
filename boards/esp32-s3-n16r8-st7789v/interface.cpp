#include "core/bus_HAL.h"
#include "core/powerSave.h"
#include "core/utils.h"
#include "hal/bright/bright.h"
#include "hal/inputs/buttons.h"
#include <Arduino.h>
#include <interface.h>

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
    pinMode(TOUCH_CS, OUTPUT);
    digitalWrite(TOUCH_CS, HIGH);
#endif

#ifdef SELECT_BTN
    hal_buttons_init(buttonsCfg(), 1);
#endif
}

void _post_setup_gpio() {
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);

#ifdef HAS_TOUCH
    pinMode(TOUCH_CS, OUTPUT);
    uint16_t calData[5];
    File caldata = LittleFS.open("/calData", "r");

    if (!caldata) {
        tft.setRotation(ROTATION);
        tft.calibrateTouch(calData, TFT_WHITE, TFT_BLACK, 10);

        caldata = LittleFS.open("/calData", "w");
        if (caldata) {
            caldata.printf(
                "%d\n%d\n%d\n%d\n%d\n", calData[0], calData[1], calData[2], calData[3], calData[4]
            );
            caldata.close();
        }
    } else {
        for (int i = 0; i < 5; i++) {
            String line = caldata.readStringUntil('\n');
            calData[i] = line.toInt();
        }
        caldata.close();
    }
    tft.setTouch(calData);
#endif
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
    static unsigned long tm = 0;
    static unsigned long lastAlive = 0;
    if (millis() - lastAlive > 2000) {
        lastAlive = millis();
        Serial.println("InputHandler alive");
    }

    if (millis() - tm < 200 && !LongPress) return;

#ifdef HAS_TOUCH
    BruceTouchPoint t;
    checkPowerSaveTime();
    bool _IH_touched = tft.getTouch(&t.x, &t.y);
    Serial.printf("getTouch returned: %d (x=%d y=%d)\n", _IH_touched, t.x, t.y);
    if (_IH_touched) {
        NextPress = false;
        PrevPress = false;
        UpPress = false;
        DownPress = false;
        SelPress = false;
        EscPress = false;
        AnyKeyPress = false;
        NextPagePress = false;
        PrevPagePress = false;
        touchPoint.pressed = false;

        if (bruceConfigPins.rotation == 3) {
            t.y = (tftHeight + 20) - t.y;
            t.x = tftWidth - t.x;
        }
        if (bruceConfigPins.rotation == 0) {
            uint16_t tmp = t.x;
            t.x = map((tftHeight + 20) - t.y, 0, 320, 0, 240);
            t.y = map(tmp, 0, 240, 0, 320);
        }
        if (bruceConfigPins.rotation == 2) {
            uint16_t tmp = t.x;
            t.x = map(t.y, 0, 320, 0, 240);
            t.y = map(tftWidth - tmp, 0, 240, 0, 320);
        }

        if (!wakeUpScreen()) AnyKeyPress = true;
        else return;

        touchPoint.x = t.x;
        touchPoint.y = t.y;
        touchPoint.pressed = true;
        touchHeatMap(touchPoint);
        tm = millis();
    }
#endif

#ifdef SELECT_BTN
    hal_buttons_poll_1(buttonsCfg());
#endif
}

void powerOff() {}

void checkReboot() {}
