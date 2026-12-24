#include "ProvisioningPage.h"

#include <algorithm>

namespace {
    // Colours: the red of the printed case, darker in dark mode.
    constexpr const char* Style =
        "<style>"
        "*{box-sizing:border-box}"
        "[hidden]{display:none!important}"
        "body{margin:0;background:#c3171a;color:#fff;font:17px/1.45 system-ui,sans-serif;"
        "-webkit-text-size-adjust:100%}"
        "main{max-width:440px;min-height:100vh;min-height:100svh;margin:auto;padding:32px 24px;"
        "display:flex;flex-direction:column}"
        "h1{margin:0;font-size:40px;line-height:1.15;letter-spacing:-.025em;overflow-wrap:anywhere;"
        "text-wrap:balance}"
        "p{margin:14px 0 0;font-size:18px}"
        "a{color:inherit;padding:14px 0}"
        "input,button{font:inherit;color:inherit}"
        ":focus-visible{outline:3px solid;outline-offset:2px}"
        "ul{list-style:none;margin:28px 0 0;padding:0}"
        "li button{width:100%;padding:13px 0;border:0;border-top:1px solid #ffffff59;background:none;"
        "text-align:left;font-size:20px;overflow-wrap:anywhere}"
        ".form{margin-top:28px;display:flex;flex-direction:column}"
        "#password{height:56px;margin-top:6px;padding:0 14px;border:0;border-radius:6px;"
        "background:#fff;color:#1c1d1e}"
        ".show{display:flex;align-items:center;gap:10px;min-height:44px}"
        ".show input{width:20px;height:20px;accent-color:#1b1c1d}"
        ".action{display:block;height:56px;margin-top:14px;padding:0;border:0;border-radius:6px;"
        "background:#1b1c1d;font-weight:600;line-height:56px;text-align:center;text-decoration:none}"
        ".error{margin-top:20px;padding:12px 14px;border-radius:6px;background:#fff;color:#a01013;"
        "font-size:17px;font-weight:600}"
        ".news{margin:auto 0}"
        ".news .action{margin-top:28px}"
        "svg{display:block;width:72px;margin-bottom:28px}"
        ".code{margin:32px 0 16px;font-size:56px;font-weight:700;line-height:1;letter-spacing:.06em}"
        "@media(prefers-color-scheme:dark){body{background:#7d0f12}}"
        "</style>";

    // The heart bitmap of the e-paper screens, as a path.
    constexpr const char* Heart =
        "<svg viewBox=\"3 1 26 23\" shape-rendering=\"crispEdges\" aria-hidden=\"true\">"
        "<path fill=\"currentColor\" d=\"M7 1h7v1H7zM18 1h7v1h-7zM5 2h10v1H5zM17 2h10v1H17z"
        "M4 3h24v2H4zM3 5h26v7H3zM4 12h24v2H4zM5 14h22v2H5zM6 16h20v1H6zM7 17h18v1H7z"
        "M8 18h16v1H8zM9 19h14v1H9zM10 20h12v1H10zM12 21h8v1h-8zM13 22h6v1h-6zM15 23h2v1h-2z\"/>"
        "</svg>";

    std::string escaped(const std::string& text) {
        std::string result;
        result.reserve(text.length());

        for (const char character : text) {
            switch (character) {
                case '&': result += "&amp;"; break;
                case '<': result += "&lt;"; break;
                case '>': result += "&gt;"; break;
                case '"': result += "&quot;"; break;
                case '\'': result += "&#39;"; break;
                default: result += character;
            }
        }

        return result;
    }

    /**
     * @param refreshTo Address the page moves on to by itself after two
     * seconds, or an empty string to stay.
     */
    std::string document(const std::string& content, const std::string& refreshTo = "") {
        std::string html =
            "<!DOCTYPE html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\">"
            "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">";

        if (!refreshTo.empty()) {
            html += "<meta http-equiv=\"refresh\" content=\"2;url=" + refreshTo + "\">";
        }

        html += "<title>Connected Heart</title>";
        html += Style;
        html += "</head><body><main>";
        html += content;
        html += "</main></body></html>";

        return html;
    }

    std::string news(const std::string& title, const std::string& content) {
        return std::string("<div class=\"news\">") + Heart
            + "<h1>" + title + "</h1>" + content + "</div>";
    }
}

std::string ProvisioningPage::scanning() {
    return document(news("Procurando redes Wi-Fi", "<p>Leva alguns segundos.</p>"), "/");
}

std::string ProvisioningPage::networks(const std::vector<std::string>& ssids) {
    std::vector<std::string> listed;
    std::string items;

    for (const std::string& ssid : ssids) {
        if (ssid.empty() || std::find(listed.begin(), listed.end(), ssid) != listed.end()) {
            continue;
        }

        listed.push_back(ssid);

        const std::string name = escaped(ssid);
        items += "<li><button name=\"ssid\" value=\"" + name + "\">" + name + "</button></li>";
    }

    if (listed.empty()) {
        return document(news(
            "Nenhuma rede encontrada",
            "<p>Deixe o coração mais perto do roteador e busque de novo.</p>"
            "<a class=\"action\" href=\"/scan\">Buscar novamente</a>"
        ));
    }

    return document(
        "<h1>Qual é o seu Wi-Fi?</h1>"
        "<form action=\"/\"><ul>" + items + "</ul></form>"
        "<a href=\"/scan\">Buscar novamente</a>"
    );
}

std::string ProvisioningPage::password(const std::string& ssid, const bool failed) {
    const std::string name = escaped(ssid);

    std::string content = "<h1>Qual é a senha de " + name + "?</h1>";

    if (failed) {
        content +=
            "<p class=\"error\" role=\"alert\">"
            "Não foi possível conectar. Confira a senha e tente de novo.</p>";
    }

    content +=
        "<form class=\"form\" method=\"post\" action=\"/connect\">"
        "<input type=\"hidden\" name=\"ssid\" value=\"" + name + "\">"
        "<label for=\"password\">Senha</label>"
        "<input type=\"password\" id=\"password\" name=\"password\" maxlength=\"64\" "
        "autocapitalize=\"none\" autocomplete=\"off\" spellcheck=\"false\">"
        "<label class=\"show\" id=\"show\" hidden><input type=\"checkbox\" "
        "onclick=\"document.getElementById('password').type=checked?'text':'password'\">"
        "Mostrar senha</label>"
        "<button class=\"action\">Conectar</button></form>"
        "<a href=\"/\">Escolher outra rede</a>"
        "<script>document.getElementById('show').hidden=false</script>";

    return document(content);
}

std::string ProvisioningPage::connecting() {
    return document(news("Conectando", "<p>Pode levar até 15 segundos.</p>"), "/status");
}

std::string ProvisioningPage::connected(const std::string& pairingCode) {
    if (pairingCode.empty()) {
        return document(news(
            "Conectado",
            "<p>O coração voltou para a sua rede. Pode fechar esta página.</p>"
        ));
    }

    return document(news(
        "Conectado",
        "<p>Falta só o código. Envie para quem vai te mandar mensagens:</p>"
        "<div class=\"code\">" + pairingCode + "</div>"
        "<p>A pessoa manda o código para o bot no Telegram.</p>"
    ));
}
