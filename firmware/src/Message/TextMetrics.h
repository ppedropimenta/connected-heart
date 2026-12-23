#pragma once

#include <cstddef>

/**
 * @brief Measures display text (see DisplayText) in the cells it takes on
 * the screen. The font is monospaced, so layout needs nothing else.
 */
namespace TextMetrics {
    /**
     * @brief The number of cells one glyph occupies.
     */
    [[nodiscard]] size_t cellWidth(char glyph);

    /**
     * @brief The number of cells text occupies.
     *
     * @param text Null-terminated display text.
     */
    [[nodiscard]] size_t displayedLength(const char* text);
}
