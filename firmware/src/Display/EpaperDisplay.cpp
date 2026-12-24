#include "EpaperDisplay.h"

#include <Fonts/FreeMono9pt7b.h>
#include <Fonts/FreeMonoBold9pt7b.h>

#include <Core/Log.h>
#include <Core/Pins.h>
#include <Display/EmojiIcons.h>
#include <Message/DisplayText.h>
#include <Message/TextMetrics.h>

namespace {
    constexpr int16_t HEART_WIDTH = 32;
    constexpr int16_t HEART_HEIGHT = 28;

    const uint8_t HEART_BITMAP[] PROGMEM = {
        0x00, 0x00, 0x00, 0x00,
        0x01, 0xFC, 0x3F, 0x80,
        0x07, 0xFE, 0x7F, 0xE0,
        0x0F, 0xFF, 0xFF, 0xF0,
        0x0F, 0xFF, 0xFF, 0xF0,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x1F, 0xFF, 0xFF, 0xF8,
        0x0F, 0xFF, 0xFF, 0xF0,
        0x0F, 0xFF, 0xFF, 0xF0,
        0x07, 0xFF, 0xFF, 0xE0,
        0x07, 0xFF, 0xFF, 0xE0,
        0x03, 0xFF, 0xFF, 0xC0,
        0x01, 0xFF, 0xFF, 0x80,
        0x00, 0xFF, 0xFF, 0x00,
        0x00, 0x7F, 0xFE, 0x00,
        0x00, 0x3F, 0xFC, 0x00,
        0x00, 0x0F, 0xF0, 0x00,
        0x00, 0x07, 0xE0, 0x00,
        0x00, 0x01, 0x80, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };

    // Horizontal advance of both FreeMono 9pt fonts.
    constexpr int16_t CELL_WIDTH = 11;

    static_assert(EmojiIcons::WIDTH == 2 * CELL_WIDTH, "An icon takes two cells");
    static_assert(
        sizeof(EmojiIcons::BITMAPS) / sizeof(EmojiIcons::BITMAPS[0])
            == static_cast<size_t>(DisplayText::Icon::HeartEyes),
        "One bitmap for each icon"
    );

    // From a wrapped line's vertical centre down to its baseline.
    constexpr int16_t BASELINE_OFFSET = 5;

    // Rows relative to the baseline where a mark's top edge goes. Capitals
    // are two rows taller than lower-case letters in this font.
    constexpr int16_t LOWERCASE_MARK_Y = -11;
    constexpr int16_t UPPERCASE_MARK_Y = -13;
    constexpr int16_t CEDILLA_Y = 1;

    // Rows cleared from LOWERCASE_MARK_Y down to remove the dot of an i.
    constexpr int16_t I_DOT_CLEAR_HEIGHT = 4;

    struct MarkBitmap {
        const uint8_t* rows;
        int16_t width;
        int16_t height;
    };

    const uint8_t GRAVE_ROWS[] PROGMEM = {0xC0, 0x60, 0x30};
    const uint8_t ACUTE_ROWS[] PROGMEM = {0x18, 0x30, 0x60};
    const uint8_t CIRCUMFLEX_ROWS[] PROGMEM = {0x20, 0x50, 0x88};
    const uint8_t TILDE_ROWS[] PROGMEM = {0x62, 0x92, 0x8C};
    const uint8_t DIAERESIS_ROWS[] PROGMEM = {0xD8, 0xD8};
    const uint8_t CEDILLA_ROWS[] PROGMEM = {0x20, 0x10, 0xE0};

    const MarkBitmap GRAVE = {GRAVE_ROWS, 5, 3};
    const MarkBitmap ACUTE = {ACUTE_ROWS, 5, 3};
    const MarkBitmap CIRCUMFLEX = {CIRCUMFLEX_ROWS, 5, 3};
    const MarkBitmap TILDE = {TILDE_ROWS, 7, 3};
    const MarkBitmap DIAERESIS = {DIAERESIS_ROWS, 5, 2};
    const MarkBitmap CEDILLA = {CEDILLA_ROWS, 4, 3};

    const MarkBitmap* bitmapFor(const DisplayText::Mark mark) {
        switch (mark) {
            case DisplayText::Mark::Grave: return &GRAVE;
            case DisplayText::Mark::Acute: return &ACUTE;
            case DisplayText::Mark::Circumflex: return &CIRCUMFLEX;
            case DisplayText::Mark::Tilde: return &TILDE;
            case DisplayText::Mark::Diaeresis: return &DIAERESIS;
            case DisplayText::Mark::Cedilla: return &CEDILLA;
            case DisplayText::Mark::None: break;
        }

        return nullptr;
    }
}

EpaperDisplay::EpaperDisplay()
    : display_(
        GxEPD2_213_BN(
            Pins::Display::CS,
            Pins::Display::DC,
            Pins::Display::RST,
            Pins::Display::BUSY
        )
    )
{}

void EpaperDisplay::begin() {
    LOG_INFO("Initializing e-paper display");

    display_.init(
        115200,
        true,
        50,
        false
    );

    display_.setRotation(1);
    display_.setTextColor(GxEPD_BLACK);

    initialized_ = true;

    LOG_INFO(
        "E-paper display initialized: %d x %d",
        display_.width(),
        display_.height()
    );
}

void EpaperDisplay::update() {
    // No periodic processing is currently required.
}

void EpaperDisplay::setRegularFont() {
    font_ = &FreeMono9pt7b;
    display_.setFont(font_);
}

void EpaperDisplay::setBoldFont() {
    font_ = &FreeMonoBold9pt7b;
    display_.setFont(font_);
}

void EpaperDisplay::drawCenteredText(
    const String& text,
    const int16_t centerX,
    const int16_t centerY
) {
    if (text.length() == 0) {
        return;
    }

    int16_t boundsX = 0;
    int16_t boundsY = 0;

    uint16_t boundsWidth = 0;
    uint16_t boundsHeight = 0;

    display_.getTextBounds(
        text,
        0,
        0,
        &boundsX,
        &boundsY,
        &boundsWidth,
        &boundsHeight
    );

    const int16_t cursorX =
        centerX
        - static_cast<int16_t>(boundsWidth / 2)
        - boundsX;

    const int16_t cursorY =
        centerY
        - static_cast<int16_t>(boundsHeight / 2)
        - boundsY;

    display_.setCursor(cursorX, cursorY);
    display_.print(text);
}

void EpaperDisplay::drawGlyphLine(
    const String& line,
    const int16_t centerX,
    const int16_t baselineY
) {
    int16_t x =
        centerX
        - static_cast<int16_t>(measureTextWidth(line) / 2);

    for (size_t i = 0; i < line.length(); ++i) {
        drawGlyph(static_cast<uint8_t>(line[i]), x, baselineY);
        x += static_cast<int16_t>(TextMetrics::cellWidth(line[i]) * CELL_WIDTH);
    }
}

void EpaperDisplay::drawGlyph(
    const uint8_t glyph,
    const int16_t x,
    const int16_t baselineY
) {
    if (DisplayText::isIcon(static_cast<char>(glyph))) {
        // Centred on the line, like the letters beside it.
        display_.drawBitmap(
            x,
            baselineY - BASELINE_OFFSET - EmojiIcons::HEIGHT / 2,
            EmojiIcons::BITMAPS[glyph - static_cast<uint8_t>(DisplayText::Icon::Heart)],
            EmojiIcons::WIDTH,
            EmojiIcons::HEIGHT,
            GxEPD_BLACK
        );
        return;
    }

    char base;
    const MarkBitmap* mark = bitmapFor(
        DisplayText::decompose(static_cast<char>(glyph), base)
    );

    display_.setCursor(x, baselineY);
    display_.write(static_cast<uint8_t>(base));

    if (mark == nullptr) {
        return;
    }

    // An accent takes the place of the dot on a lower-case i.
    if (base == 'i') {
        display_.fillRect(x, baselineY + LOWERCASE_MARK_Y, CELL_WIDTH, I_DOT_CLEAR_HEIGHT, GxEPD_WHITE);
    }

    const GFXglyph& shape = font_->glyph[base - font_->first];

    const int16_t markY =
        mark == &CEDILLA
            ? CEDILLA_Y
            : (base >= 'a' ? LOWERCASE_MARK_Y : UPPERCASE_MARK_Y);

    display_.drawBitmap(
        x + shape.xOffset + (shape.width - mark->width) / 2,
        baselineY + markY,
        mark->rows,
        mark->width,
        mark->height,
        GxEPD_BLACK
    );
}

void EpaperDisplay::drawCenteredWrappedText(
    const String& text,
    const int16_t centerX,
    const int16_t centerY,
    const int16_t maxWidth,
    const uint8_t maxLines,
    const int16_t lineHeight
) {
    if (maxLines == 0) {
        return;
    }

    const uint8_t effectiveMaxLines =
        maxLines > MAX_WRAPPED_LINES
            ? MAX_WRAPPED_LINES
            : maxLines;

    if (text.length() == 0) {
        return;
    }

    String lines[MAX_WRAPPED_LINES];

    uint8_t lineCount = 0;
    String currentLine;

    int start = 0;

    while (start < text.length()) {
        while (
            start < text.length() &&
            text[start] == ' '
        ) {
            ++start;
        }

        if (start >= text.length()) {
            break;
        }

        int end = text.indexOf(' ', start);

        if (end < 0) {
            end = text.length();
        }

        String word = text.substring(start, end);

        int next = end + 1;

        /*
         * A word wider than the whole line, such as a run of emoji, is
         * split between glyphs. It starts in the room left on the current
         * line, so an accepted message does not run out of lines.
         */
        if (measureTextWidth(word) > maxWidth) {
            const String prefix =
                currentLine.length() == 0 ? String() : currentLine + " ";

            String head = word;

            while (head.length() > 0 && measureTextWidth(prefix + head) > maxWidth) {
                head.remove(head.length() - 1);
            }

            // No room at all: the word starts on the next line instead.
            if (head.length() == 0) {
                head = word;

                while (head.length() > 1 && measureTextWidth(head) > maxWidth) {
                    head.remove(head.length() - 1);
                }
            }

            word = head;
            next = start + word.length();
        }

        String candidate;

        if (currentLine.length() == 0) {
            candidate = word;
        } else {
            candidate = currentLine + " " + word;
        }

        if (measureTextWidth(candidate) <= maxWidth) {
            currentLine = candidate;
        } else {
            if (lineCount >= effectiveMaxLines) {
                break;
            }

            lines[lineCount++] = currentLine;
            currentLine = word;

            if (lineCount == effectiveMaxLines) {
                break;
            }
        }

        start = next;
    }

    bool truncated = start < text.length();

    if (currentLine.length() > 0 && lineCount < effectiveMaxLines) {
        lines[lineCount++] = currentLine;
    } else if (currentLine.length() > 0) {
        truncated = true;
    }

    if (lineCount == 0) {
        return;
    }

    if (truncated) {
        String lastLine = lines[lineCount - 1];

        while (lastLine.length() > 0 && measureTextWidth(lastLine + "...") > maxWidth) {
            lastLine.remove(lastLine.length() - 1);
        }

        lines[lineCount - 1] = lastLine + "...";
    }

    const int16_t totalHeight =
        static_cast<int16_t>(
            (lineCount - 1) * lineHeight
        );

    const int16_t firstLineCenterY =
        centerY - (totalHeight / 2);

    for (uint8_t i = 0; i < lineCount; ++i) {
        drawGlyphLine(
            lines[i],
            centerX,
            firstLineCenterY +
                static_cast<int16_t>(i * lineHeight) +
                BASELINE_OFFSET
        );
    }
}

void EpaperDisplay::drawHeart(
    const int16_t centerX,
    const int16_t centerY
) {
    const int16_t x =
        centerX - HEART_WIDTH / 2;

    const int16_t y =
        centerY - HEART_HEIGHT / 2;

    display_.drawBitmap(
        x,
        y,
        HEART_BITMAP,
        HEART_WIDTH,
        HEART_HEIGHT,
        GxEPD_BLACK
    );
}

void EpaperDisplay::drawConnectionErrorIndicator() {
    /*
     * Small crossed wireless-style indicator.
     *
     * It intentionally avoids text so it consumes very little screen area.
     */

    constexpr int16_t indicatorWidth = 18;

    const int16_t x =
        display_.width() - indicatorWidth - 4;

    constexpr int16_t y = 5;

    // Upper signal segment.
    display_.drawLine(
        x,
        y + 4,
        x + 8,
        y,
        GxEPD_BLACK
    );

    display_.drawLine(
        x + 8,
        y,
        x + 16,
        y + 4,
        GxEPD_BLACK
    );

    // Middle signal segment.
    display_.drawLine(
        x + 4,
        y + 8,
        x + 8,
        y + 6,
        GxEPD_BLACK
    );

    display_.drawLine(
        x + 8,
        y + 6,
        x + 12,
        y + 8,
        GxEPD_BLACK
    );

    // Signal point.
    display_.fillCircle(
        x + 8,
        y + 12,
        1,
        GxEPD_BLACK
    );

    // Slash = unavailable.
    display_.drawLine(
        x + 2,
        y,
        x + 15,
        y + 14,
        GxEPD_BLACK
    );
}

int16_t EpaperDisplay::width() const {
    return display_.width();
}

int16_t EpaperDisplay::height() const {
    return display_.height();
}

bool EpaperDisplay::isInitialized() const {
    return initialized_;
}

void EpaperDisplay::prepareDrawing() {
    display_.setRotation(1);
    display_.setTextColor(GxEPD_BLACK);
    display_.setFullWindow();
}

uint16_t EpaperDisplay::measureTextWidth(
    const String& text
) {
    return static_cast<uint16_t>(
        TextMetrics::displayedLength(text.c_str()) * CELL_WIDTH
    );
}
