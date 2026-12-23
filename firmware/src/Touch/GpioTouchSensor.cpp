#include "GpioTouchSensor.h"

#include <Arduino.h>

#include "Core/Config.h"
#include "Core/Log.h"
#include "Core/Pins.h"

namespace {
    /*
     * Several samples per Config::TouchDebounceMs. Same priority as the
     * LED render task: one above Arduino's loop task, well below Wi-Fi.
     */
    constexpr TickType_t SAMPLE_INTERVAL_TICKS = pdMS_TO_TICKS(10);
    constexpr uint32_t SAMPLE_TASK_STACK_BYTES = 2048;
    constexpr UBaseType_t SAMPLE_TASK_PRIORITY = 2;
}

void GpioTouchSensor::begin() {
    pinMode(Pins::Touch::TOUCH, INPUT);

    stableState_ = rawState();
    lastRawState_ = stableState_;
    lastChangeAt_ = millis();

    xTaskCreate(
        sampleTask,
        "touch",
        SAMPLE_TASK_STACK_BYTES,
        this,
        SAMPLE_TASK_PRIORITY,
        nullptr
    );
}

void GpioTouchSensor::sampleTask(void* self) {
    auto* sensor = static_cast<GpioTouchSensor*>(self);
    TickType_t lastWake = xTaskGetTickCount();

    for (;;) {
        sensor->sample();
        vTaskDelayUntil(&lastWake, SAMPLE_INTERVAL_TICKS);
    }
}

void GpioTouchSensor::update() {
    // Sampling happens in sampleTask(); see GpioTouchSensor.h.
}

void GpioTouchSensor::sample() {
    const bool raw = rawState();
    const unsigned long now = millis();

    if (raw != lastRawState_) {
        lastRawState_ = raw;
        lastChangeAt_ = now;
    }

    if (raw != stableState_ && now - lastChangeAt_ >= Config::TouchDebounceMs) {
        const bool isPress = raw && !stableState_;

        stableState_ = raw;

        if (isPress) {
            portENTER_CRITICAL(&lock_);
            pending_ = true;
            portEXIT_CRITICAL(&lock_);
        }
    }
}

bool GpioTouchSensor::wasPressed() {
    portENTER_CRITICAL(&lock_);
    const bool pressed = pending_;
    pending_ = false;
    portEXIT_CRITICAL(&lock_);

    if (pressed) {
        LOG_DEBUG("Touch press detected");
    }

    return pressed;
}

bool GpioTouchSensor::rawState() const {
    return digitalRead(Pins::Touch::TOUCH) == HIGH;
}
