#pragma once

#include <string>

/**
 * @brief The text encoding the heart stores, measures and draws.
 *
 * Display text is one byte per glyph: printable ASCII as itself, the
 * Portuguese accented letters and ç/Ç as their ISO-8859-1 (Latin-1) code
 * points. Codes 0x01-0x08 are reserved for emoji icons and are not produced
 * yet.
 */
namespace DisplayText {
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
     * invalid UTF-8, byte by byte.
     *
     * @param text Null-terminated UTF-8 string. Must not be null.
     */
    std::string fromUtf8(const char* text);
}
