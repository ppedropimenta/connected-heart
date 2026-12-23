#include <unity.h>

#include "Communication/MessageTextResolver.h"

void setUp() {}
void tearDown() {}

void test_feeling_command_resolves_to_a_predefined_message() {
    const HeartMessage message = MessageTextResolver::resolve("/love");

    TEST_ASSERT_EQUAL(static_cast<int>(MessageKind::Predefined), static_cast<int>(message.kind()));
    TEST_ASSERT_EQUAL(static_cast<int>(Feeling::Love), static_cast<int>(message.feeling()));
}

void test_plain_text_resolves_to_a_custom_message_with_that_text() {
    const HeartMessage message = MessageTextResolver::resolve("Bom dia, meu amor!");

    TEST_ASSERT_EQUAL(static_cast<int>(MessageKind::Custom), static_cast<int>(message.kind()));
    TEST_ASSERT_EQUAL_STRING("Bom dia, meu amor!", message.text());
}

void test_unknown_slash_command_resolves_to_a_custom_message_verbatim() {
    const HeartMessage message = MessageTextResolver::resolve("/unknown");

    TEST_ASSERT_EQUAL(static_cast<int>(MessageKind::Custom), static_cast<int>(message.kind()));
    TEST_ASSERT_EQUAL_STRING("/unknown", message.text());
}

void test_lowercase_accented_letters_become_latin1_codes() {
    const HeartMessage message = MessageTextResolver::resolve("áàâãäçéèêëíìïóòôõöúùü");

    TEST_ASSERT_EQUAL_STRING(
        "\xE1\xE0\xE2\xE3\xE4\xE7\xE9\xE8\xEA\xEB\xED\xEC\xEF\xF3\xF2\xF4\xF5\xF6\xFA\xF9\xFC",
        message.text());
    TEST_ASSERT_EQUAL(21, message.displayedTextLength());
}

void test_uppercase_accented_letters_become_latin1_codes() {
    const HeartMessage message = MessageTextResolver::resolve("ÁÀÂÃÄÇÉÈÊËÍÌÏÓÒÔÕÖÚÙÜ");

    TEST_ASSERT_EQUAL_STRING(
        "\xC1\xC0\xC2\xC3\xC4\xC7\xC9\xC8\xCA\xCB\xCD\xCC\xCF\xD3\xD2\xD4\xD5\xD6\xDA\xD9\xDC",
        message.text());
    TEST_ASSERT_EQUAL(21, message.displayedTextLength());
}

void test_line_breaks_and_tabs_become_spaces() {
    const HeartMessage message = MessageTextResolver::resolve("bom\ndia\tamor");

    TEST_ASSERT_EQUAL_STRING("bom dia amor", message.text());
}

void test_emoji_and_unsupported_characters_are_dropped() {
    const HeartMessage message = MessageTextResolver::resolve(u8"a\U0001F600b ñ€û\x01\x7F c");

    TEST_ASSERT_EQUAL_STRING("ab  c", message.text());
    TEST_ASSERT_EQUAL(5, message.displayedTextLength());
}

void test_invalid_utf8_is_dropped_byte_by_byte() {
    // A stray continuation byte, a lead byte cut off by a letter, and a
    // sequence cut off by the end of the text.
    const HeartMessage message = MessageTextResolver::resolve("a\xA7" "b\xC3" "c\xF0\x9F\x98");

    TEST_ASSERT_EQUAL_STRING("abc", message.text());
}

void test_overlong_utf8_is_dropped() {
    // "a" and "ç" padded into longer sequences than UTF-8 allows.
    const HeartMessage message = MessageTextResolver::resolve("x\xC1\xA1\xE0\x83\xA7y");

    TEST_ASSERT_EQUAL_STRING("xy", message.text());
}

int main(int argc, char** argv) {
    UNITY_BEGIN();

    RUN_TEST(test_feeling_command_resolves_to_a_predefined_message);
    RUN_TEST(test_plain_text_resolves_to_a_custom_message_with_that_text);
    RUN_TEST(test_unknown_slash_command_resolves_to_a_custom_message_verbatim);

    RUN_TEST(test_lowercase_accented_letters_become_latin1_codes);
    RUN_TEST(test_uppercase_accented_letters_become_latin1_codes);

    RUN_TEST(test_line_breaks_and_tabs_become_spaces);
    RUN_TEST(test_emoji_and_unsupported_characters_are_dropped);
    RUN_TEST(test_invalid_utf8_is_dropped_byte_by_byte);

    RUN_TEST(test_overlong_utf8_is_dropped);

    return UNITY_END();
}
