#pragma once

#include <cstddef>
#include <cstring>

#include "Feeling.h"
#include "MessageKind.h"
#include "TextMetrics.h"
#include "Core/Config.h"

/**
 * @brief A single piece of affection sent to a Connected Heart.
 *
 * A HeartMessage carries either text (a Custom Message) or a Feeling
 * (a Predefined Message), never both and never neither. There is no way
 * to construct one in an incomplete state.
 */
struct HeartMessage {
    /**
     * Byte capacity of the text buffer. Display text is one byte per glyph,
     * and no glyph is less than one cell, so this holds any message within
     * MaximumMessageLength.
     */
    static constexpr size_t TextCapacity = Config::MaximumMessageLength + 1;

    /**
     * @brief Creates a Predefined Message carrying the given Feeling.
     */
    explicit HeartMessage(const Feeling feeling)
        : kind_(MessageKind::Predefined)
    {
        payload_.feeling = feeling;
    }

    /**
     * @brief Creates a Custom Message carrying its own text.
     *
     * @param text Null-terminated display text (see DisplayText). Must not
     * be null.
     * Text beyond TextCapacity - 1 bytes is truncated. displayedTextLength()
     * is measured on text as given here, before that truncation, so a
     * caller checking it against a length limit sees the true length even
     * when the text overflows the buffer.
     */
    explicit HeartMessage(const char* text)
        : kind_(MessageKind::Custom)
        , displayedTextLength_(TextMetrics::displayedLength(text))
    {
        std::strncpy(payload_.text, text, TextCapacity - 1);
        payload_.text[TextCapacity - 1] = '\0';
    }

    [[nodiscard]] MessageKind kind() const { return kind_; }

    /**
     * @brief The Feeling this message carries.
     *
     * Only meaningful when kind() is MessageKind::Predefined.
     */
    [[nodiscard]] Feeling feeling() const { return payload_.feeling; }

    /**
     * @brief The text this message carries.
     *
     * Only meaningful when kind() is MessageKind::Custom.
     */
    [[nodiscard]] const char* text() const { return payload_.text; }

    /**
     * @brief The displayed length of this message's text.
     *
     * Only meaningful when kind() is MessageKind::Custom. Measured once,
     * at construction, from the text as originally given — including any
     * part beyond TextCapacity - 1 bytes that text() itself no longer
     * carries — so a caller enforcing a length limit is comparing against
     * the sender's true text, not against whatever survived truncation
     * into the fixed buffer.
     */
    [[nodiscard]] size_t displayedTextLength() const { return displayedTextLength_; }

private:
    /**
     * @brief Holds either a Feeling or text, never both at once.
     *
     * Both members are trivial types, so a plain union needs no manual
     * lifetime handling here: whichever constructor runs writes exactly
     * one member, and callers are expected to read it back through the
     * matching accessor for kind().
     */
    union Payload {
        Feeling feeling;
        char text[TextCapacity];
    };

    MessageKind kind_;
    Payload payload_;
    size_t displayedTextLength_ = 0;
};
