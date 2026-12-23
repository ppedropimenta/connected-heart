/**
* @file NeoPixelLed.h
 * @brief Led rendering each LedPattern as a colour and rhythm on a single
 * NeoPixel.
 */

#pragma once

#include <Adafruit_NeoPixel.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "Led/Led.h"

/**
 * @brief Drives the notification NeoPixel from whichever LedPattern was
 * last shown.
 *
 * Frames are drawn by a dedicated FreeRTOS task started in begin(), not
 * by update(): the main loop regularly blocks for seconds at a time (a
 * TLS round trip to Telegram, a full e-paper refresh), and a rhythm
 * driven from the loop froze on whatever brightness it had when the loop
 * stalled. update() is therefore a no-op on the device.
 */
class NeoPixelLed final : public Led {
public:
    NeoPixelLed();

    void begin() override;
    void update() override;
    void show(LedPattern pattern) override;

private:
    static void renderTask(void* self);

    void render();

    Adafruit_NeoPixel pixel_;

    /*
     * Written by show() on the main loop, read by the render task; both
     * accesses go through lock_.
     */
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    LedPattern pattern_ = LedPattern::Off;
    unsigned long patternStartedAt_ = 0;

    /*
     * The pattern that was showing when pattern_ last switched to Off,
     * and when it had started; rendered under a fading envelope for
     * Config::LedFadeOutMs. Off when there is nothing to fade.
     */
    LedPattern fadingPattern_ = LedPattern::Off;
    unsigned long fadingPatternStartedAt_ = 0;
};
