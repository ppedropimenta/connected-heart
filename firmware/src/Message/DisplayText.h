#pragma once

#include <string>

/**
 * @brief The text encoding the heart stores, measures and draws.
 *
 * Display text is one byte per glyph: printable ASCII as itself, the
 * Portuguese accented letters and ç/Ç as their ISO-8859-1 (Latin-1) code
 * points, and the emoji the heart has icons for as the codes of Icon.
 */
namespace DisplayText {
    /**
     * @brief The glyph codes of the emoji icons, one for each family of
     * emoji. The display's bitmaps are in this order.
     */
    enum class Icon : char {
        Heart = 0x01,
        GrinningSmile,
        ClosedSmile,
        Sun,
        Moon,
        FoldedHands,
        Kiss,
        HeartEyes
    };

    [[nodiscard]] bool isIcon(char glyph);

    enum class Mark {
        None,
        Grave,
        Acute,
        Circumflex,
        Tilde,
        Diaeresis,
        Cedilla
    };

    /**
     * @brief Splits an accented letter into its ASCII base letter and mark.
     *
     * The one list of the accented letters the heart can show: conversion
     * keeps exactly these, and the display draws them from it.
     *
     * @param glyph A glyph of display text.
     * @param base Set to the base letter, or to glyph itself when there is
     * no mark.
     */
    Mark decompose(char glyph, char& base);

    /**
     * @brief Converts sender-typed UTF-8 into display text.
     *
     * Line breaks and tabs become spaces, so the words around them stay
     * apart. Anything else the heart cannot show is dropped, and so is
     * invalid UTF-8, byte by byte. A zero-width joiner drops the emoji
     * joined on by it.
     *
     * @param text Null-terminated UTF-8 string. Must not be null.
     */
    std::string fromUtf8(const char* text);
}
