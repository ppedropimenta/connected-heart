#include "DisplayText.h"

#include <cstddef>
#include <cstdint>

namespace {
    /**
     * Decodes the UTF-8 sequence starting at bytes and returns its length,
     * or 0 if it is truncated, overlong or starts with a stray byte.
     */
    size_t decode(const unsigned char* bytes, uint32_t& codePoint) {
        size_t length;
        uint32_t smallest; // Anything below this fits in a shorter sequence.

        if (bytes[0] < 0x80) {
            codePoint = bytes[0];
            return 1;
        } else if ((bytes[0] & 0xE0) == 0xC0) {
            length = 2;
            smallest = 0x80;
            codePoint = bytes[0] & 0x1F;
        } else if ((bytes[0] & 0xF0) == 0xE0) {
            length = 3;
            smallest = 0x800;
            codePoint = bytes[0] & 0x0F;
        } else if ((bytes[0] & 0xF8) == 0xF0) {
            length = 4;
            smallest = 0x10000;
            codePoint = bytes[0] & 0x07;
        } else {
            return 0;
        }

        for (size_t i = 1; i < length; ++i) {
            // The terminator is not a continuation byte, so this never reads past it.
            if ((bytes[i] & 0xC0) != 0x80) {
                return 0;
            }

            codePoint = (codePoint << 6) | (bytes[i] & 0x3F);
        }

        return codePoint >= smallest ? length : 0;
    }

}

DisplayText::Mark DisplayText::decompose(const char glyph, char& base) {
    const auto code = static_cast<unsigned char>(glyph);
    base = glyph;

    if (code < 0xC0) {
        return Mark::None;
    }

    // The table lists lower-case codes; each capital sits 0x20 below.
    const bool isUppercase = code < 0xE0;
    char letter;
    Mark mark;

    switch (isUppercase ? code + 0x20 : code) {
        case 0xE0: letter = 'a'; mark = Mark::Grave; break;
        case 0xE1: letter = 'a'; mark = Mark::Acute; break;
        case 0xE2: letter = 'a'; mark = Mark::Circumflex; break;
        case 0xE3: letter = 'a'; mark = Mark::Tilde; break;
        case 0xE4: letter = 'a'; mark = Mark::Diaeresis; break;
        case 0xE7: letter = 'c'; mark = Mark::Cedilla; break;
        case 0xE8: letter = 'e'; mark = Mark::Grave; break;
        case 0xE9: letter = 'e'; mark = Mark::Acute; break;
        case 0xEA: letter = 'e'; mark = Mark::Circumflex; break;
        case 0xEB: letter = 'e'; mark = Mark::Diaeresis; break;
        case 0xEC: letter = 'i'; mark = Mark::Grave; break;
        case 0xED: letter = 'i'; mark = Mark::Acute; break;
        case 0xEF: letter = 'i'; mark = Mark::Diaeresis; break;
        case 0xF2: letter = 'o'; mark = Mark::Grave; break;
        case 0xF3: letter = 'o'; mark = Mark::Acute; break;
        case 0xF4: letter = 'o'; mark = Mark::Circumflex; break;
        case 0xF5: letter = 'o'; mark = Mark::Tilde; break;
        case 0xF6: letter = 'o'; mark = Mark::Diaeresis; break;
        case 0xF9: letter = 'u'; mark = Mark::Grave; break;
        case 0xFA: letter = 'u'; mark = Mark::Acute; break;
        case 0xFC: letter = 'u'; mark = Mark::Diaeresis; break;
        default: return Mark::None;
    }

    base = isUppercase ? static_cast<char>(letter - 'a' + 'A') : letter;

    return mark;
}

std::string DisplayText::fromUtf8(const char* text) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(text);
    std::string result;

    while (*bytes != '\0') {
        uint32_t codePoint = 0;
        const size_t length = decode(bytes, codePoint);

        if (length == 0) {
            ++bytes;
            continue;
        }

        bytes += length;

        char base;

        if (codePoint == '\n' || codePoint == '\r' || codePoint == '\t') {
            result += ' ';
        } else if ((codePoint >= 0x20 && codePoint <= 0x7E)
                   || (codePoint <= 0xFF && decompose(static_cast<char>(codePoint), base) != Mark::None)) {
            result += static_cast<char>(codePoint);
        }
    }

    return result;
}
