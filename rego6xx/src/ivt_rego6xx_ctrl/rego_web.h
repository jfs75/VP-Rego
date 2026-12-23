/**
 * Own web page for the IVT Rego6xx controller: custom registers and the
 * register scanner. Served at /rego by the ESPHome web server (ESP32 only).
 *
 * Only read commands (0x02, 0x04) can be triggered from this page. Custom
 * register addresses are stored through the controller, which uses the
 * template text entities in the YAML so they survive a reboot.
 */
#pragma once

#include "esphome/core/defines.h"

#if defined(USE_WEBSERVER) && defined(USE_ESP32)

#include "esphome/components/web_server_base/web_server_base.h"

namespace esphome
{
namespace ivt_rego6xx_ctrl
{

class IVTRego6xxCtrl;

/**
 * HTTP handler for /rego, /rego/data, /rego/add, /rego/remove, /rego/scan
 * and /rego/baseline.
 */
class RegoWebHandler : public AsyncWebHandler
{
public:

    /**
     * Constructs the handler.
     *
     * @param[in] ctrl  The controller.
     */
    explicit RegoWebHandler(IVTRego6xxCtrl* ctrl) : m_ctrl(ctrl)
    {
    }

    /** Only GET requests below /rego are handled. */
    bool canHandle(AsyncWebServerRequest* request) const override;

    /** Handle the request. */
    void handleRequest(AsyncWebServerRequest* request) override;

    /** Login for all remote control of the panel: keys, knob, access level and fast restart. */
    static void setAccessAuth(const char* username, const char* password)
    {
        s_user = username;
        s_pass = password;
    }

private:

    IVTRego6xxCtrl* m_ctrl; /**< The controller. */

    /** True if the request carries the login for the panel. Otherwise the answer has been sent. */
    bool isPanelAllowed(AsyncWebServerRequest* request) const;

    static const char* s_user; /**< User name for the panel control. */
    static const char* s_pass; /**< Password for the panel control. */
};

} /* namespace ivt_rego6xx_ctrl */
} /* namespace esphome */

#endif /* USE_WEBSERVER && USE_ESP32 */
