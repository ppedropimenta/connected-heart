#include "NeoPixelLed.h"

#include <Arduino.h>
#include <math.h>

#include "Core/Config.h"
#include "Core/Pins.h"

namespace {
    constexpr uint16_t PIXEL_COUNT = 3;
    constexpr uint8_t FULL_BRIGHTNESS = 255;

    /*
     * ~50 fps is smooth for every rhythm here (the shortest, a Reveal
     * thump, rises and falls over ~180 ms). The task runs one priority
     * above Arduino's loop task so it preempts the loop's CPU-bound work
     * such as a TLS handshake, and well below the Wi-Fi stack's tasks.
     */
    constexpr TickType_t RENDER_INTERVAL_TICKS = pdMS_TO_TICKS(20);
    constexpr uint32_t RENDER_TASK_STACK_BYTES = 3072;
    constexpr UBaseType_t RENDER_TASK_PRIORITY = 2;

    /*
     * Deliberately dim: NotificationPulse runs unattended for hours,
     * potentially in a dark bedroom. Provisional pending hardware
     * tuning.
     */
    constexpr uint8_t NOTIFICATION_MAX_BRIGHTNESS = 40;

    /*
     * Clearly brighter than the Notification breath it follows, so the
     * tap visibly "wakes" the heart, without being glaring in a dark
     * room. Tuned on the assembled heart.
     */
    constexpr uint8_t REVEAL_MAX_BRIGHTNESS = 120;

    /*
     * The second thump ("dub") of each heartbeat, as a share of the
     * first ("lub"): a real heartbeat is not two equal beats.
     */
    constexpr float REVEAL_SECOND_THUMP_SCALE = 0.6f;

    struct Rgb {
        uint8_t red;
        uint8_t green;
        uint8_t blue;
    };

    constexpr Rgb BLACK = {0, 0, 0};

    /**
     * @brief 0 at both ends of a cycle, 1 in the middle, slowing into and
     * out of each end. phase is in [0, 1).
     */
    float raisedCosine(const float phase) {
        return 0.5f - 0.5f * cosf(2.0f * static_cast<float>(M_PI) * phase);
    }

    /**
     * @brief Slow, eased rise and fall once per period, scaled to
     * maxBrightness, for the rhythms meant to read as breathing.
     *
     * Squaring the raised cosine keeps the eye's roughly logarithmic
     * response from making the dim half of the cycle look rushed.
     */
    uint8_t breatheSmooth(
        const unsigned long elapsedMs,
        const unsigned long periodMs,
        const uint8_t maxBrightness
    ) {
        const float phase = static_cast<float>(elapsedMs % periodMs) / static_cast<float>(periodMs);
        const float wave = raisedCosine(phase);

        return static_cast<uint8_t>(wave * wave * maxBrightness + 0.5f);
    }

    /**
     * @brief On for the first onMs of every period, off for the rest.
     */
    bool squareWave(
        const unsigned long elapsedMs,
        const unsigned long periodMs,
        const unsigned long onMs
    ) {
        return (elapsedMs % periodMs) < onMs;
    }

    /**
     * @brief Two eased brightness pulses, a strong "lub" then a softer
     * "dub", followed by a rest, mimicking a heartbeat.
     */
    uint8_t doubleThump(
        const unsigned long elapsedMs,
        const unsigned long periodMs,
        const uint8_t maxBrightness
    ) {
        const unsigned long phase = elapsedMs % periodMs;
        const unsigned long thumpMs = periodMs / 5;
        const unsigned long gapMs = thumpMs / 3;
        const unsigned long secondThumpStart = thumpMs + gapMs;

        float level = 0.0f;

        if (phase < thumpMs) {
            level = raisedCosine(static_cast<float>(phase) / thumpMs);
        } else if (phase >= secondThumpStart && phase < secondThumpStart + thumpMs) {
            level = REVEAL_SECOND_THUMP_SCALE
                * raisedCosine(static_cast<float>(phase - secondThumpStart) / thumpMs);
        }

        return static_cast<uint8_t>(level * maxBrightness + 0.5f);
    }

    /**
     * @brief A colour whose channels are scaled by brightness out of a
     * fixed 0-255 range.
     *
     * brightness is always relative to full scale rather than to a
     * pattern's own cap, so a dim pattern (a low brightness ceiling passed
     * to breatheSmooth(), squareWave(), or doubleThump()) actually stays
     * dim instead of the cap cancelling out against itself.
     */
    Rgb atBrightness(
        const uint8_t maxRed,
        const uint8_t maxGreen,
        const uint8_t maxBlue,
        const uint8_t brightness
    ) {
        return {
            static_cast<uint8_t>((static_cast<uint16_t>(maxRed) * brightness) / FULL_BRIGHTNESS),
            static_cast<uint8_t>((static_cast<uint16_t>(maxGreen) * brightness) / FULL_BRIGHTNESS),
            static_cast<uint8_t>((static_cast<uint16_t>(maxBlue) * brightness) / FULL_BRIGHTNESS)
        };
    }

    /**
     * @brief The colour pattern shows elapsedMs after it started.
     */
    Rgb colorFor(const LedPattern pattern, const unsigned long elapsedMs) {
        switch (pattern) {
            case LedPattern::Off:
                return BLACK;

            case LedPattern::Setup:
                return atBrightness(
                    0, 0, 255,
                    breatheSmooth(elapsedMs, Config::LedSetupBreathePeriodMs, FULL_BRIGHTNESS)
                );

            case LedPattern::Connecting:
                return atBrightness(
                    0, 0, 255,
                    squareWave(elapsedMs, Config::LedConnectingBlinkPeriodMs, Config::LedConnectingBlinkPeriodMs / 3)
                        ? FULL_BRIGHTNESS
                        : 0
                );

            case LedPattern::NotificationPulse:
                return atBrightness(
                    255, 25, 0,
                    breatheSmooth(elapsedMs, Config::LedPulsePeriodMs, NOTIFICATION_MAX_BRIGHTNESS)
                );

            case LedPattern::RevealHeartbeat:
                return atBrightness(
                    255, 25, 0,
                    doubleThump(elapsedMs, Config::LedRevealThumpPeriodMs, REVEAL_MAX_BRIGHTNESS)
                );

            case LedPattern::ConnectionError:
                return atBrightness(
                    255, 140, 0,
                    squareWave(elapsedMs, Config::LedConnectionErrorBlinkPeriodMs, Config::LedConnectionErrorBlinkOnMs)
                        ? FULL_BRIGHTNESS
                        : 0
                );
        }

        return BLACK;
    }

    /**
     * @brief Scales color by an eased envelope falling from 1 to 0 over
     * Config::LedFadeOutMs, fadeElapsedMs into the fade.
     */
    Rgb faded(const Rgb color, const unsigned long fadeElapsedMs) {
        const float remaining = 1.0f - static_cast<float>(fadeElapsedMs) / Config::LedFadeOutMs;
        const float envelope = remaining * remaining;

        return {
            static_cast<uint8_t>(color.red * envelope + 0.5f),
            static_cast<uint8_t>(color.green * envelope + 0.5f),
            static_cast<uint8_t>(color.blue * envelope + 0.5f)
        };
    }
}

NeoPixelLed::NeoPixelLed()
    : pixel_(PIXEL_COUNT, Pins::NotificationLed::LED_DATA, NEO_GRB + NEO_KHZ800)
{
}

void NeoPixelLed::begin() {
    pixel_.begin();
    pixel_.clear();
    pixel_.show();

    xTaskCreate(
        renderTask,
        "led",
        RENDER_TASK_STACK_BYTES,
        this,
        RENDER_TASK_PRIORITY,
        nullptr
    );
}

void NeoPixelLed::renderTask(void* self) {
    auto* led = static_cast<NeoPixelLed*>(self);
    TickType_t lastWake = xTaskGetTickCount();

    for (;;) {
        led->render();
        vTaskDelayUntil(&lastWake, RENDER_INTERVAL_TICKS);
    }
}

void NeoPixelLed::show(const LedPattern pattern) {
    portENTER_CRITICAL(&lock_);

    if (pattern != pattern_) {
        const unsigned long now = millis();

        /*
         * Switching off fades the outgoing pattern away rather than
         * cutting it: the outgoing rhythm keeps running under a falling
         * envelope, so a heartbeat ends as softer and softer beats
         * instead of stopping mid-thump.
         */
        if (pattern == LedPattern::Off) {
            fadingPattern_ = pattern_;
            fadingPatternStartedAt_ = patternStartedAt_;
        } else {
            fadingPattern_ = LedPattern::Off;
        }

        pattern_ = pattern;
        patternStartedAt_ = now;
    }

    portEXIT_CRITICAL(&lock_);
}

void NeoPixelLed::update() {
    // Frames come from renderTask(); see NeoPixelLed.h.
}

void NeoPixelLed::render() {
    portENTER_CRITICAL(&lock_);
    const LedPattern pattern = pattern_;
    const unsigned long startedAt = patternStartedAt_;
    const LedPattern fadingPattern = fadingPattern_;
    const unsigned long fadingStartedAt = fadingPatternStartedAt_;
    portEXIT_CRITICAL(&lock_);

    const unsigned long now = millis();
    const unsigned long elapsedMs = now - startedAt;

    Rgb color = colorFor(pattern, elapsedMs);

    if (pattern == LedPattern::Off
        && fadingPattern != LedPattern::Off
        && elapsedMs < Config::LedFadeOutMs
    ) {
        color = faded(colorFor(fadingPattern, now - fadingStartedAt), elapsedMs);
    }

    pixel_.fill(Adafruit_NeoPixel::Color(color.red, color.green, color.blue));
    pixel_.show();
}
