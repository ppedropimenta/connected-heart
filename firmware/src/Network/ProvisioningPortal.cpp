#include "ProvisioningPortal.h"

#include <Arduino.h>
#include <WiFi.h>

#include "Core/Config.h"
#include "Core/Log.h"
#include "ProvisioningPage.h"

constexpr std::uint16_t ProvisioningPortal::DnsPort;
constexpr std::uint16_t ProvisioningPortal::HttpPort;

ProvisioningPortal::ProvisioningPortal(NvsCredentialSource& credentialSource, PairingSource& pairingSource)
    : credentialSource_(credentialSource)
    , pairingSource_(pairingSource)
{
}

void ProvisioningPortal::begin() {
    if (active_) {
        return;
    }

    LOG_INFO("Starting provisioning portal, AP '%s'", Config::ProvisioningApSsid);

    /*
     * The access point is intentionally open: asking for an AP password
     * before the configuration page can even be reached would add exactly
     * the kind of friction the portal exists to remove. It only stays up
     * for the short Setup window.
     */
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(Config::ProvisioningApSsid);

    dnsServer_.start(DnsPort, "*", WiFi.softAPIP());

    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/scan", HTTP_GET, [this]() { handleScan(); });
    server_.on("/connect", HTTP_POST, [this]() { handleConnect(); });
    server_.on("/status", HTTP_GET, [this]() { handleStatus(); });
    server_.onNotFound([this]() { handleNotFound(); });
    server_.begin();

    active_ = true;
    wifiConfirmed_ = false;
    connectAttempt_ = ConnectAttempt::None;
}

void ProvisioningPortal::end() {
    if (!active_) {
        return;
    }

    LOG_INFO("Stopping provisioning portal");

    server_.stop();
    dnsServer_.stop();
    WiFi.scanDelete();
    WiFi.softAPdisconnect(true);

    active_ = false;
}

void ProvisioningPortal::update() {
    if (!active_) {
        return;
    }

    dnsServer_.processNextRequest();
    server_.handleClient();
    pollConnectAttempt();
}

bool ProvisioningPortal::active() const {
    return active_;
}

bool ProvisioningPortal::justProvisioned() {
    if (!wifiConfirmed_ || !pairingSource_.isPaired()) {
        return false;
    }

    wifiConfirmed_ = false;
    return true;
}

void ProvisioningPortal::pollConnectAttempt() {
    if (connectAttempt_ != ConnectAttempt::InProgress) {
        return;
    }

    if (WiFi.status() == WL_CONNECTED) {
        LOG_INFO("Provisioning attempt succeeded: SSID '%s'", pendingSsid_.c_str());

        /*
         * Only a confirmed-working network is persisted, so a wrong
         * password never leaves storage in a state that would make the
         * next boot think the heart is provisioned.
         */
        credentialSource_.save({pendingSsid_.c_str(), pendingPassword_.c_str()});

        /*
         * Setup does not end the moment WiFi connects: it
         * also waits on pairing, which can take a while if the Sender is
         * slow to send the code. WifiManager isn't handed this connection
         * until that full handoff (see justProvisioned()), so this is
         * armed here to keep the link alive on its own for however long
         * that wait turns out to be.
         */
        WiFi.setAutoReconnect(true);

        connectAttempt_ = ConnectAttempt::Succeeded;
        wifiConfirmed_ = true;
        return;
    }

    if (millis() - connectAttemptStartedAt_ >= Config::ProvisioningConnectTimeoutMs) {
        LOG_WARN("Provisioning attempt failed: SSID '%s'", pendingSsid_.c_str());

        WiFi.disconnect();
        connectAttempt_ = ConnectAttempt::Failed;
    }
}

void ProvisioningPortal::handleRoot() {
    /*
     * A phone that dropped off the access point and came back opens the
     * root again. Once an attempt is under way or has succeeded, the
     * recipient belongs on its page, not back at the list of networks.
     */
    if (connectAttempt_ == ConnectAttempt::InProgress || connectAttempt_ == ConnectAttempt::Succeeded) {
        handleStatus();
        return;
    }

    const String ssid = server_.arg("ssid");

    if (ssid.length() > 0) {
        sendPage(ProvisioningPage::password(ssid.c_str(), false));
        return;
    }

    sendNetworks();
}

void ProvisioningPortal::handleScan() {
    if (WiFi.scanComplete() != WIFI_SCAN_RUNNING) {
        WiFi.scanDelete();
    }

    redirectToRoot();
}

void ProvisioningPortal::handleStatus() {
    switch (connectAttempt_) {
        case ConnectAttempt::InProgress:
            sendPage(ProvisioningPage::connecting());
            return;

        case ConnectAttempt::Succeeded:
            /*
             * The code only appears here because sending it has no effect
             * before the heart is online. A heart that is already paired is
             * in ADR-0004's automatic recovery and has no code to send.
             */
            sendPage(ProvisioningPage::connected(
                pairingSource_.isPaired() ? "" : pairingSource_.pairingCode()
            ));
            return;

        case ConnectAttempt::Failed:
            sendPage(ProvisioningPage::password(pendingSsid_.c_str(), true));
            return;

        case ConnectAttempt::None:
            sendNetworks();
            return;
    }
}

void ProvisioningPortal::handleNotFound() {
    /*
     * Captive portal detection: phones probe an arbitrary URL right after
     * joining and expect either a 204 (already has internet) or a redirect
     * to the portal. Redirecting everything unknown here is what makes the
     * configuration page pop up on its own instead of the recipient having
     * to find it.
     */
    redirectToRoot();
}

void ProvisioningPortal::handleConnect() {
    const String ssid = server_.arg("ssid");
    const String password = server_.arg("password");

    if (ssid.length() == 0) {
        redirectToRoot();
        return;
    }

    LOG_INFO("Provisioning attempt: SSID '%s'", ssid.c_str());

    pendingSsid_ = ssid;
    pendingPassword_ = password;
    connectAttempt_ = ConnectAttempt::InProgress;
    connectAttemptStartedAt_ = millis();

    WiFi.begin(ssid.c_str(), password.c_str());

    sendPage(ProvisioningPage::connecting());
}

void ProvisioningPortal::sendNetworks() {
    /*
     * The scan itself is async (scanNetworks(true)); this only polls
     * scanComplete(), so neither the web server nor the rest of the loop
     * ever blocks on it.
     */
    const int16_t count = WiFi.scanComplete();

    if (count < 0) {
        if (count == WIFI_SCAN_FAILED) {
            WiFi.scanNetworks(true);
        }

        sendPage(ProvisioningPage::scanning());
        return;
    }

    std::vector<std::string> ssids;

    for (int16_t i = 0; i < count; ++i) {
        ssids.push_back(WiFi.SSID(i).c_str());
    }

    sendPage(ProvisioningPage::networks(ssids));
}

void ProvisioningPortal::sendPage(const std::string& page) {
    /*
     * Each address shows whatever step Setup is at, so a page kept by the
     * browser would be out of date.
     */
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "text/html", page.c_str());
}

void ProvisioningPortal::redirectToRoot() {
    server_.sendHeader(
        "Location",
        String("http://") + WiFi.softAPIP().toString(),
        true
    );
    server_.send(302, "text/plain", "");
}
