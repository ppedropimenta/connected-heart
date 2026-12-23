/**
* @file GpioTouchSensor.h
 * @brief Debounced TouchSensor reading a digital touch module on the pin
 * configured as Pins::Touch::TOUCH.
 */

#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "Touch/TouchSensor.h"

/**
 * @brief Reads the touch surface's digital output and debounces it.
 *
 * Assumes an active-high touch module (HIGH while touched). The pin is
 * sampled by a dedicated FreeRTOS task started in begin(), not by
 * update(): the TTP223 is momentary, and the main loop regularly blocks
 * for seconds at a time (a TLS round trip to Telegram, a full e-paper
 * refresh), so a tap that began and ended inside one of those stalls was
 * never seen. The task latches the press; wasPressed() hands it to the
 * main loop whenever the loop next gets there. update() is a no-op.
 */
class GpioTouchSensor final : public TouchSensor {
public:
    void begin() override;
    void update() override;
    bool wasPressed() override;

private:
    static void sampleTask(void* self);

    void sample();

    [[nodiscard]]
    bool rawState() const;

    // Touched only by the sample task after begin().
    bool stableState_ = false;
    bool lastRawState_ = false;
    unsigned long lastChangeAt_ = 0;

    // Shared between the sample task and the main loop, under lock_.
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
    bool pending_ = false;
};
