#include <unity.h>

#include <string>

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
    const HeartMessage message = MessageTextResolver::resolve(u8"a\U0001F923b ñ€û\x01\x7F c");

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

// Each family member, sent bare and with each variation selector.
template <size_t count>
static void assertFamily(const char* const (&members)[count], const char* icon) {
    for (size_t i = 0; i < count; ++i) {
        for (const char* selector : {"", u8"\uFE0E", u8"\uFE0F"}) {
            const std::string sent = std::string(members[i]) + selector;
            const HeartMessage message = MessageTextResolver::resolve(sent.c_str());

            TEST_ASSERT_EQUAL_STRING(icon, message.text());
        }
    }
}

void test_heart_family_becomes_its_icon() {
    const char* const members[] = {u8"\u2764", u8"\u2665", u8"\U0001F493", u8"\U0001F495", u8"\U0001F496", u8"\U0001F497", u8"\U0001F498", u8"\U0001F49E", u8"\U0001F499", u8"\U0001F49A", u8"\U0001F49B", u8"\U0001F49C", u8"\U0001F5A4", u8"\U0001F90D", u8"\U0001F90E", u8"\U0001F9E1"};

    assertFamily(members, "\x01");
}

void test_grinning_smile_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F600", u8"\U0001F603", u8"\U0001F604", u8"\U0001F601"};

    assertFamily(members, "\x02");
}

void test_closed_smile_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F642", u8"\U0001F60A", u8"\u263A"};

    assertFamily(members, "\x03");
}

void test_sun_family_becomes_its_icon() {
    const char* const members[] = {u8"\u2600", u8"\U0001F31E"};

    assertFamily(members, "\x04");
}

void test_moon_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F319", u8"\U0001F31B", u8"\U0001F31C"};

    assertFamily(members, "\x05");
}

void test_folded_hands_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F64F"};

    assertFamily(members, "\x06");
}

void test_kiss_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F618", u8"\U0001F617", u8"\U0001F619", u8"\U0001F61A"};

    assertFamily(members, "\x07");
}

void test_heart_eyes_family_becomes_its_icon() {
    const char* const members[] = {u8"\U0001F60D", u8"\U0001F970"};

    assertFamily(members, "\x08");
}

void test_folded_hands_keep_their_icon_with_any_skin_tone() {
    const HeartMessage message = MessageTextResolver::resolve(
        u8"\U0001F64F\U0001F3FB\U0001F64F\U0001F3FC\U0001F64F\U0001F3FD\U0001F64F\U0001F3FE\U0001F64F\U0001F3FF");

    TEST_ASSERT_EQUAL_STRING("\x06\x06\x06\x06\x06", message.text());
}

void test_icons_sit_inline_and_count_two_each() {
    const HeartMessage message = MessageTextResolver::resolve(u8"bom dia \u2600\uFE0F te amo \u2764\uFE0F");

    TEST_ASSERT_EQUAL_STRING("bom dia \x04 te amo \x01", message.text());
    TEST_ASSERT_EQUAL(20, message.displayedTextLength());
}

void test_a_message_of_only_emoji_keeps_its_icons() {
    const HeartMessage message = MessageTextResolver::resolve(u8"\U0001F618\u2764\uFE0F");

    TEST_ASSERT_EQUAL_STRING("\x07\x01", message.text());
    TEST_ASSERT_EQUAL(4, message.displayedTextLength());
}

void test_a_message_of_only_unsupported_emoji_is_empty() {
    const HeartMessage message = MessageTextResolver::resolve(u8"\U0001F923\U0001F525\U0001F44D\U0001F3FD");

    TEST_ASSERT_EQUAL_STRING("", message.text());
}

void test_joined_sequence_keeps_only_its_leading_supported_emoji() {
    // Heart on fire, then a smile joined to two more emoji, then a letter.
    const HeartMessage message = MessageTextResolver::resolve(
        u8"\u2764\uFE0F\u200D\U0001F525 \U0001F642\u200D\u2194\uFE0F\u200D\U0001F618a");

    TEST_ASSERT_EQUAL_STRING("\x01 \x03" "a", message.text());
}

void test_joined_sequence_with_an_unsupported_leading_emoji_is_dropped() {
    // Couple with heart: person, heart, person.
    const HeartMessage message = MessageTextResolver::resolve(
        u8"a\U0001F469\u200D\u2764\uFE0F\u200D\U0001F468b");

    TEST_ASSERT_EQUAL_STRING("ab", message.text());
}

void test_stray_joiner_does_not_eat_the_following_letter() {
    const HeartMessage message = MessageTextResolver::resolve(u8"a\u200Dbç\u200D\u200D");

    TEST_ASSERT_EQUAL_STRING("ab\xE7", message.text());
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

    RUN_TEST(test_heart_family_becomes_its_icon);
    RUN_TEST(test_grinning_smile_family_becomes_its_icon);
    RUN_TEST(test_closed_smile_family_becomes_its_icon);
    RUN_TEST(test_sun_family_becomes_its_icon);
    RUN_TEST(test_moon_family_becomes_its_icon);
    RUN_TEST(test_folded_hands_family_becomes_its_icon);
    RUN_TEST(test_kiss_family_becomes_its_icon);
    RUN_TEST(test_heart_eyes_family_becomes_its_icon);
    RUN_TEST(test_folded_hands_keep_their_icon_with_any_skin_tone);
    RUN_TEST(test_icons_sit_inline_and_count_two_each);
    RUN_TEST(test_a_message_of_only_emoji_keeps_its_icons);
    RUN_TEST(test_a_message_of_only_unsupported_emoji_is_empty);
    RUN_TEST(test_joined_sequence_keeps_only_its_leading_supported_emoji);
    RUN_TEST(test_joined_sequence_with_an_unsupported_leading_emoji_is_dropped);
    RUN_TEST(test_stray_joiner_does_not_eat_the_following_letter);

    return UNITY_END();
}
