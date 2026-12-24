/**
 * @file ProvisioningPage.h
 * @brief The web pages the recipient sees on their phone during Setup.
 */

#pragma once

#include <string>
#include <vector>

/**
 * @brief Builds each page of the provisioning portal as a complete HTML
 * document: one question or one piece of news per page.
 *
 * Kept apart from ProvisioningPortal, which owns Wi-Fi and the web server,
 * so the pages can be tested on the host. A phone joined to the heart's
 * access point has no internet, so every page carries all it needs.
 */
namespace ProvisioningPage {
    /**
     * @brief Shown while networks are being searched for. Reloads itself.
     */
    [[nodiscard]] std::string scanning();

    /**
     * @brief The list of networks to choose from, or a way to search again
     * when there are none.
     *
     * @param ssids Network names as scanned, strongest first. Hidden (empty)
     * names and repeats, one per access point of the same network, are left
     * out.
     */
    [[nodiscard]] std::string networks(const std::vector<std::string>& ssids);

    /**
     * @brief Asks for the password of the chosen network.
     *
     * @param failed Whether the last attempt to join it failed.
     */
    [[nodiscard]] std::string password(const std::string& ssid, bool failed);

    /**
     * @brief Shown while the heart tries to join the network. Reloads into
     * the outcome.
     */
    [[nodiscard]] std::string connecting();

    /**
     * @brief The heart has joined the network.
     *
     * @param pairingCode The code still to be sent to the bot, or an empty
     * string when the heart is already paired.
     */
    [[nodiscard]] std::string connected(const std::string& pairingCode);
}
