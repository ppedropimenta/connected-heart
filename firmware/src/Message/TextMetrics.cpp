#include "TextMetrics.h"

size_t TextMetrics::cellWidth(char) {
    return 1;
}

size_t TextMetrics::displayedLength(const char* text) {
    size_t length = 0;

    for (size_t i = 0; text[i] != '\0'; ++i) {
        length += cellWidth(text[i]);
    }

    return length;
}
