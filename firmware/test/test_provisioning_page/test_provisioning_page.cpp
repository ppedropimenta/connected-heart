#include <unity.h>

#include <string>
#include <vector>

#include "Network/ProvisioningPage.h"

void setUp() {}
void tearDown() {}

namespace {
    size_t occurrences(const std::string& page, const std::string& text) {
        size_t count = 0;

        for (size_t at = page.find(text); at != std::string::npos; at = page.find(text, at + text.length())) {
            ++count;
        }

        return count;
    }

    bool contains(const std::string& page, const std::string& text) {
        return occurrences(page, text) > 0;
    }
}

void test_networks_are_offered_in_scan_order() {
    const std::string page = ProvisioningPage::networks({"Casa", "Vizinho"});

    TEST_ASSERT_TRUE(contains(page, "value=\"Casa\""));
    TEST_ASSERT_TRUE(contains(page, "value=\"Vizinho\""));
    TEST_ASSERT_TRUE(page.find(">Casa<") < page.find(">Vizinho<"));
}

void test_a_network_with_several_access_points_is_listed_once() {
    const std::string page = ProvisioningPage::networks({"Casa", "Vizinho", "Casa"});

    TEST_ASSERT_EQUAL(1, occurrences(page, "value=\"Casa\""));
    TEST_ASSERT_EQUAL(1, occurrences(page, "value=\"Vizinho\""));
}

void test_a_hidden_network_is_not_listed() {
    const std::string page = ProvisioningPage::networks({"", "Casa"});

    TEST_ASSERT_EQUAL(1, occurrences(page, "name=\"ssid\""));
}

void test_the_recipient_can_search_again_from_the_list() {
    TEST_ASSERT_TRUE(contains(ProvisioningPage::networks({"Casa"}), "href=\"/scan\""));
}

void test_no_usable_network_says_so_and_offers_another_search() {
    for (const auto& ssids : {std::vector<std::string>{}, std::vector<std::string>{""}}) {
        const std::string page = ProvisioningPage::networks(ssids);

        TEST_ASSERT_TRUE(contains(page, "Nenhuma rede encontrada"));
        TEST_ASSERT_TRUE(contains(page, "href=\"/scan\""));
    }
}

void test_a_network_name_cannot_break_the_markup() {
    const std::string name = "Rede \"do\" <b>João</b> & 'cia'";
    const std::string escaped = "Rede &quot;do&quot; &lt;b&gt;João&lt;/b&gt; &amp; &#39;cia&#39;";

    for (const auto& page : {ProvisioningPage::networks({name}), ProvisioningPage::password(name, false)}) {
        TEST_ASSERT_TRUE(contains(page, "value=\"" + escaped + "\""));
        TEST_ASSERT_FALSE(contains(page, "<b>"));
    }
}

void test_the_password_page_submits_the_chosen_network() {
    const std::string page = ProvisioningPage::password("Casa", false);

    TEST_ASSERT_TRUE(contains(page, "Qual é a senha de Casa?"));
    TEST_ASSERT_TRUE(contains(page, "action=\"/connect\""));
    TEST_ASSERT_TRUE(contains(page, "name=\"ssid\" value=\"Casa\""));
    TEST_ASSERT_TRUE(contains(page, "name=\"password\""));
    TEST_ASSERT_TRUE(contains(page, "Mostrar senha"));
    TEST_ASSERT_TRUE(contains(page, "href=\"/\""));
}

void test_only_a_failed_attempt_shows_the_error() {
    const std::string error = "Não foi possível conectar. Confira a senha e tente de novo.";

    TEST_ASSERT_FALSE(contains(ProvisioningPage::password("Casa", false), error));
    TEST_ASSERT_TRUE(contains(ProvisioningPage::password("Casa", true), error));
}

void test_waiting_pages_refresh_themselves() {
    TEST_ASSERT_TRUE(contains(ProvisioningPage::scanning(), "content=\"2;url=/\""));
    TEST_ASSERT_TRUE(contains(ProvisioningPage::connecting(), "content=\"2;url=/status\""));
}

void test_an_unpaired_heart_shows_its_code_once_connected() {
    const std::string page = ProvisioningPage::connected("048213");

    TEST_ASSERT_TRUE(contains(page, "Conectado"));
    TEST_ASSERT_TRUE(contains(page, "048213"));
    TEST_ASSERT_TRUE(contains(page, "Telegram"));
}

void test_a_paired_heart_shows_no_code_once_connected() {
    const std::string page = ProvisioningPage::connected("");

    TEST_ASSERT_TRUE(contains(page, "Conectado"));
    TEST_ASSERT_TRUE(contains(page, "Pode fechar esta página."));
    TEST_ASSERT_FALSE(contains(page, "código"));
    TEST_ASSERT_FALSE(contains(page, "Telegram"));
}

void test_every_page_is_light_and_loads_nothing_from_the_internet() {
    const std::vector<std::string> pages = {
        ProvisioningPage::scanning(),
        ProvisioningPage::networks({}),
        ProvisioningPage::networks({"Casa"}),
        ProvisioningPage::password("Casa", true),
        ProvisioningPage::connecting(),
        ProvisioningPage::connected("048213"),
        ProvisioningPage::connected("")
    };

    for (const auto& page : pages) {
        TEST_ASSERT_LESS_THAN(8 * 1024, page.length());
        TEST_ASSERT_TRUE(contains(page, "<title>Connected Heart</title>"));
        TEST_ASSERT_FALSE(contains(page, "://"));
    }
}

int main(int, char**) {
    UNITY_BEGIN();

    RUN_TEST(test_networks_are_offered_in_scan_order);
    RUN_TEST(test_a_network_with_several_access_points_is_listed_once);
    RUN_TEST(test_a_hidden_network_is_not_listed);
    RUN_TEST(test_the_recipient_can_search_again_from_the_list);
    RUN_TEST(test_no_usable_network_says_so_and_offers_another_search);
    RUN_TEST(test_a_network_name_cannot_break_the_markup);
    RUN_TEST(test_the_password_page_submits_the_chosen_network);
    RUN_TEST(test_only_a_failed_attempt_shows_the_error);
    RUN_TEST(test_waiting_pages_refresh_themselves);
    RUN_TEST(test_an_unpaired_heart_shows_its_code_once_connected);
    RUN_TEST(test_a_paired_heart_shows_no_code_once_connected);
    RUN_TEST(test_every_page_is_light_and_loads_nothing_from_the_internet);

    return UNITY_END();
}
