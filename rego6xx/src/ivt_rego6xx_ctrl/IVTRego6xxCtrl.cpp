/* MIT License
 *
 * Copyright (c) 2019 - 2025 Andreas Merkle <web@blue-andi.de>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/*******************************************************************************
    DESCRIPTION
*******************************************************************************/
/**
 * @brief  IVT rego6xx controller component.
 * @author Andreas Merkle <web@blue-andi.de>
 */

/******************************************************************************
 * Includes
 *****************************************************************************/
#include "IVTRego6xxCtrl.h"
#include "rego_web.h"
#include "custom_helpers.h"
#include "esphome/core/log.h"
#include <inttypes.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>

/******************************************************************************
 * Compiler Switches
 *****************************************************************************/

/******************************************************************************
 * Macros
 *****************************************************************************/

namespace esphome
{
namespace ivt_rego6xx_ctrl
{

/******************************************************************************
 * Types and classes
 *****************************************************************************/

/******************************************************************************
 * Prototypes
 *****************************************************************************/

/******************************************************************************
 * Local Variables
 *****************************************************************************/

/**
 * Logger tag of this component.
 */
static const char* TAG = "ivt_rego6xx_ctrl.component";

/** Log tag for the register scanner. */
static const char* SCAN_TAG = "rego_scan";

/** Logger tag for the RAM search. */
static const char* SEARCH_TAG = "rego_sok";

/** Log tag for the error log. */
static const char* ERROR_TAG = "rego_larm";

/** Log tag for writes to the heat pump. */
static const char* WRITE_TAG = "rego_skriv";

/** Log tag for simulated key presses. */
static const char* KEY_TAG = "rego_knapp";

/** Logger tag for the clock sync. */
static const char* CLK_TAG = "rego_klocka";

/******************************************************************************
 * Public Methods
 *****************************************************************************/

void IVTRego6xxCtrl::setup()
{
    /* Start all timers responsible for reading from heatpump.
     * The exact order will be determined by the state machine.
     */
    m_sensorTimer.start(SENSOR_READ_INITIAL);
    m_binarySensorTimer.start(SENSOR_READ_INITIAL);
    m_textSensorTimer.start(SENSOR_READ_INITIAL);
    m_numberTimer.start(SENSOR_READ_INITIAL);

#if defined(USE_WEBSERVER) && defined(USE_ESP32)
    /* Own web page for custom registers and the register scanner: /rego */
    if (nullptr != web_server_base::global_web_server_base)
    {
        /* Without the global login: RegoWebHandler asks for it itself when the access level is raised. */
        web_server_base::global_web_server_base->add_handler_without_auth(new RegoWebHandler(this));
    }
#endif
}

void IVTRego6xxCtrl::loop()
{
    /* Between each heatpump command/response there shall be a pause to avoid
     * the Rego6xx controller to be overloaded.
     */
    if (true == m_pauseTimer.isTimerRunning())
    {
        /* Continue heatpump communication? */
        if (true == m_pauseTimer.isTimeout())
        {
            m_pauseTimer.stop();

            /* Check buttons first and numbers as second whether there are updates required.
             * This gurantees that the user can press a button or change a number and it will
             * be processed immediately.
             */
            m_state = STATE_BUTTONS;
        }
    }

    if (false == m_pauseTimer.isTimerRunning())
    {
        processStateMachine();
    }

    /* Process the heatpump Rego6xx controller. */
    m_ctrl.process();
}

void IVTRego6xxCtrl::dump_config()
{
    ESP_LOGCONFIG(TAG, "IVT rego6xx controller component");
}

void IVTRego6xxCtrl::registerSensor(IVTRego6xxSensor* sensor)
{
    if ((nullptr != sensor) && (m_sensorCount < MAX_SENSORS))
    {
        m_sensors[m_sensorCount] = sensor;

        ++m_sensorCount;
    }
    else
    {
        ESP_LOGE(TAG, "Failed to register sensor '%s'!", LOG_STR_ARG(sensor->get_log_name()));
    }
}

void IVTRego6xxCtrl::registerBinarySensor(IVTRego6xxBinarySensor* binarySensor)
{
    if ((nullptr != binarySensor) && (m_binarySensorCount < MAX_BINARY_SENSORS))
    {
        m_binarySensors[m_binarySensorCount] = binarySensor;

        ++m_binarySensorCount;
    }
    else
    {
        ESP_LOGE(TAG, "Failed to register binary sensor '%s'!", LOG_STR_ARG(binarySensor->get_log_name()));
    }
}

void IVTRego6xxCtrl::registerTextSensor(IVTRego6xxTextSensor* textSensor)
{
    if ((nullptr != textSensor) && (m_textSensorCount < MAX_TEXT_SENSORS))
    {
        m_textSensors[m_textSensorCount] = textSensor;

        ++m_textSensorCount;
    }
    else
    {
        ESP_LOGE(TAG, "Failed to register text sensor '%s'!", LOG_STR_ARG(textSensor->get_log_name()));
    }
}

void IVTRego6xxCtrl::registerButton(IVTRego6xxButton* button)
{
#ifdef USE_IVT_REGO6XX_BUTTON
    if ((nullptr != button) && (m_buttonCount < MAX_BUTTONS))
    {
        m_buttons[m_buttonCount] = button;

        ++m_buttonCount;
    }
    else
    {
        ESP_LOGE(TAG, "Failed to register button '%s'!", LOG_STR_ARG(button->get_log_name()));
    }
#else
    (void)button;
#endif
}

void IVTRego6xxCtrl::registerNumber(IVTRego6xxNumber* number)
{
#ifdef USE_IVT_REGO6XX_NUMBER
    if ((nullptr != number) && (m_numberCount < MAX_NUMBERS))
    {
        m_numbers[m_numberCount] = number;

        ++m_numberCount;
    }
    else
    {
        ESP_LOGE(TAG, "Failed to register number '%s'!", LOG_STR_ARG(number->get_log_name()));
    }
#else
    (void)number;
#endif
}

/******************************************************************************
 * Protected Methods
 *****************************************************************************/

/******************************************************************************
 * Private Methods
 *****************************************************************************/

IVTRego6xxCtrl::State IVTRego6xxCtrl::getPendingState(IVTRego6xxCtrl::State currentState)
{
    State prevState = currentState;

    if (m_sensorCount > m_currentSensorIndex)
    {
        prevState = STATE_SENSORS;
    }
    else if (m_binarySensorCount > m_currentBinarySensorIndex)
    {
        prevState = STATE_BINARY_SENSORS;
    }
    else if (m_textSensorCount > m_currentTextSensorIndex)
    {
        prevState = STATE_TEXT_SENSORS;
    }
    else if (m_buttonCount > m_currentButtonIndex)
    {
        prevState = STATE_BUTTONS;
    }
    else if (m_numberCount > m_currentNumberIndex)
    {
        prevState = STATE_NUMBERS;
    }
    else
    {
        ;
    }

    return prevState;
}

void IVTRego6xxCtrl::processStateMachine()
{
    State nextState = m_state;

    switch (m_state)
    {
    case STATE_BUTTONS:
        if (false == processButtons())
        {
            nextState = STATE_NUMBERS_UPDATE;
        }
        break;

    case STATE_NUMBERS_UPDATE:
        if (false == processNumberUpdates())
        {
            nextState = STATE_TOOLS;
        }
        break;

    case STATE_TOOLS:
        if (false == processTools())
        {
            nextState = STATE_TEXT_SENSORS;
        }
        break;

    case STATE_TEXT_SENSORS:
        if (false == processTextSensors())
        {
            /* If all numbers handled, continue with the pending state.
             * The pending state is the one, which has been paused before
             * because of the button press.
             */
            nextState = getPendingState(STATE_TEXT_SENSORS);

            if (STATE_TEXT_SENSORS == nextState)
            {
                nextState = STATE_SENSORS;
            }
        }
        break;

    case STATE_SENSORS:
        if (false == processSensors())
        {
            nextState = STATE_BINARY_SENSORS;
        }
        break;

    case STATE_BINARY_SENSORS:
        if (false == processBinarySensors())
        {
            nextState = STATE_NUMBERS;
        }
        break;

    case STATE_NUMBERS:
        if (false == processNumbers())
        {
            nextState = STATE_BUTTONS;
        }
        break;

    default:
        nextState = STATE_BUTTONS;
        break;
    }

    m_state = nextState;
}

bool IVTRego6xxCtrl::processButtons()
{
#ifdef USE_IVT_REGO6XX_BUTTON
    bool isPending = false;

    /* If no command is pending, request next button. */
    if (nullptr == m_confirmRsp)
    {
        /* If all buttons are handled, start from the beginning. */
        if (m_buttonCount <= m_currentButtonIndex)
        {
            m_currentButtonIndex = 0U;
        }
        else
        {
            ++m_currentButtonIndex;
        }

        while (m_buttonCount > m_currentButtonIndex)
        {
            IVTRego6xxButton* currentButton = m_buttons[m_currentButtonIndex];
            bool              isPressed     = currentButton->isPressed();

            if (true == isPressed)
            {
                uint8_t  cmdId = currentButton->getCmdId();
                uint16_t addr  = currentButton->getAddr();
                uint32_t value = currentButton->getValue();

                /* Fast restart: move the "time since compressor stop" timer forward so only
                 * FAST_RESTART_LEFT_S of the restart lock remains, like service menu 5.6.
                 * The value is computed from what the pump reported, and the timer is only
                 * ever moved forward (the lock is never made longer). Volatile, no flash write. */
                if ((Rego6xxCtrl::CMD_ID_WRITE_TIMER_REG == cmdId) && (FAST_RESTART_ADDR == addr))
                {
                    float timeLeftS = NAN; /* Timer 0x04:0x000A in seconds. */
                    float restartS  = NAN; /* System register 0x0061 in seconds. */

                    for (size_t sIdx = 0U; sIdx < m_sensorCount; ++sIdx)
                    {
                        IVTRego6xxSensor* s = m_sensors[sIdx];

                        if ((Rego6xxCtrl::CMD_ID_READ_TIMER_REG == s->getCmdId()) && (FAST_RESTART_ADDR == s->getAddr()))
                        {
                            timeLeftS = s->state;
                        }
                        else if ((Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG == s->getCmdId()) && (RESTART_TIME_ADDR == s->getAddr()))
                        {
                            restartS = s->state;
                        }
                    }

                    if ((true == std::isnan(timeLeftS)) || (true == std::isnan(restartS)) ||
                        (restartS < 60.0F) || (restartS > 3600.0F))
                    {
                        ESP_LOGW(WRITE_TAG, "Snabbåterstart: timer 0x04:0x000A eller 0x0061 är inte läst än, inget skrivet.");
                        setWebMessage("Snabbåterstart: pumpens timer är inte läst än, inget skrivet.");
                        ++m_currentButtonIndex;
                        continue;
                    }

                    /* The pump holds the timer at 3600 while the compressor runs: no lock to shorten. */
                    if (timeLeftS >= 3599.5F)
                    {
                        ESP_LOGW(WRITE_TAG, "Snabbåterstart: kompressorn går (timer 3600), inget skrivet.");
                        setWebMessage("Snabbåterstart: kompressorn går, det finns ingen spärr att korta.");
                        ++m_currentButtonIndex;
                        continue;
                    }

                    const uint32_t target = 3600U - static_cast<uint32_t>(restartS + 0.5F) + FAST_RESTART_LEFT_S;

                    if (timeLeftS <= static_cast<float>(target))
                    {
                        ESP_LOGW(WRITE_TAG, "Snabbåterstart: spärren har redan högst %u s kvar (timer %.0f), inget skrivet.",
                                 FAST_RESTART_LEFT_S, timeLeftS);
                        setWebMessage("Snabbåterstart: spärren har redan högst 20 s kvar, inget skrivet.");
                        ++m_currentButtonIndex;
                        continue;
                    }

                    value          = target;
                    m_verifyTarget = target;
                    ESP_LOGI(WRITE_TAG, "Snabbåterstart: timer 0x000A %.0f -> %" PRIu32 " (spärr %.0f s -> %u s).",
                             timeLeftS, value, timeLeftS - (3600.0F - restartS), FAST_RESTART_LEFT_S);
                }

                ESP_LOGI(TAG, "Write button '%s' 0x%06" PRIX32 " with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentButton->get_log_name()), value, cmdId, addr);
                m_confirmRsp = m_ctrl.writeStd(cmdId, addr, value);

                if (nullptr == m_confirmRsp)
                {
                    ESP_LOGE(WRITE_TAG, "Knapp '%s': kunde inte skicka 0x%02X:0x%04X = 0x%06" PRIX32 "!", LOG_STR_ARG(currentButton->get_log_name()), cmdId, addr, value);
                }
                else
                {
                    /* Force text sensor update with display information. */
                    m_textSensorTimer.start(0U);
                    break;
                }
            }

            ++m_currentButtonIndex;
        }
    }
    /* Command response received? */
    else if ((true == m_confirmRsp->isUsed()) &&
             (false == m_confirmRsp->isPending()))
    {
        IVTRego6xxButton* currentButton = m_buttons[m_currentButtonIndex];
        const bool        isFastRestart = (Rego6xxCtrl::CMD_ID_WRITE_TIMER_REG == currentButton->getCmdId()) &&
                                          (FAST_RESTART_ADDR == currentButton->getAddr());

        if ((true == isFastRestart) &&
            ((true == m_confirmRsp->isTimeout()) || (Rego6xxCtrl::DEV_ADDR_HOST != m_confirmRsp->getDevAddr())))
        {
            setWebMessage("Snabbåterstart: inget svar från pumpen, försök igen.");
        }

        if (true == m_confirmRsp->isTimeout())
        {
            ESP_LOGW(WRITE_TAG, "Knapp '%s': inget svar från pumpen.", LOG_STR_ARG(currentButton->get_log_name()));
        }
        else if (false == m_confirmRsp->isValid())
        {
            ESP_LOGW(WRITE_TAG, "Knapp '%s': ogiltigt svar från pumpen.", LOG_STR_ARG(currentButton->get_log_name()));
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_confirmRsp->getDevAddr())
        {
            ESP_LOGW(WRITE_TAG, "Knapp '%s': svaret hade fel mottagare.", LOG_STR_ARG(currentButton->get_log_name()));
        }
        else
        {
            ESP_LOGI(WRITE_TAG, "Knapp '%s': 0x%02X:0x%04X skriven, pumpen kvitterade.", LOG_STR_ARG(currentButton->get_log_name()),
                     currentButton->getCmdId(), currentButton->getAddr());

            /* Fast restart: read the timer back a few times to see whether the write stuck. */
            if (true == isFastRestart)
            {
                m_verifyLeft    = VERIFY_READS;
                m_verifyNo      = 0U;
                m_verifyStartMs = millis();
                m_verifyNextMs  = m_verifyStartMs;
            }
        }

        m_ctrl.release();
        m_confirmRsp = nullptr;

        ++m_currentButtonIndex;

        /* Pause until next sensor will be read. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (m_buttonCount > m_currentButtonIndex)
    {
        /* Continue reading the buttons. */
        isPending = true;
    }

    return isPending;
#else
    return false;
#endif
}

bool IVTRego6xxCtrl::processNumberUpdates()
{
#ifdef USE_IVT_REGO6XX_NUMBER
    bool isPending = false;

    /* No write in flight: look for a number with a requested update, always from the start. */
    if (nullptr == m_confirmRsp)
    {
        m_currentNumberUpdateIndex = 0U;

        while (m_numberCount > m_currentNumberUpdateIndex)
        {
            IVTRego6xxNumber* currentNumber = m_numbers[m_currentNumberUpdateIndex];

            if (true == currentNumber->isUpdateRequested())
            {
                uint8_t  cmdId = currentNumber->getWriteCmdId();
                uint16_t addr  = currentNumber->getWriteAddr();

                m_writeValue   = currentNumber->getValue();

                uint32_t value = currentNumber->toRaw(m_writeValue);

                ESP_LOGI(WRITE_TAG, "Write number '%s' 0x%04" PRIX32 " with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentNumber->get_log_name()), value, cmdId, addr);
                m_confirmRsp = m_ctrl.writeStd(cmdId, addr, value);

                if (nullptr == m_confirmRsp)
                {
                    /* Bus busy: keep the request and try again in the next cycle. */
                    ESP_LOGW(WRITE_TAG, "Write number '%s' postponed, bus busy.", LOG_STR_ARG(currentNumber->get_log_name()));
                    currentNumber->requestWrite(m_writeValue);
                    m_currentNumberUpdateIndex = m_numberCount;
                }

                break;
            }

            ++m_currentNumberUpdateIndex;
        }
    }
    /* Command response received? */
    else if ((true == m_confirmRsp->isUsed()) &&
             (false == m_confirmRsp->isPending()))
    {
        IVTRego6xxNumber* currentNumber = m_numbers[m_currentNumberUpdateIndex];
        bool              isOk          = false;
        char              buf[96];

        if (true == m_confirmRsp->isTimeout())
        {
            ESP_LOGW(WRITE_TAG, "Write number '%s' response timeout.", LOG_STR_ARG(currentNumber->get_log_name()));
        }
        else if (false == m_confirmRsp->isValid())
        {
            ESP_LOGW(WRITE_TAG, "Write number '%s' response invalid.", LOG_STR_ARG(currentNumber->get_log_name()));
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_confirmRsp->getDevAddr())
        {
            ESP_LOGW(WRITE_TAG, "Write number '%s' response has wrong destination.", LOG_STR_ARG(currentNumber->get_log_name()));
        }
        else
        {
            ESP_LOGI(WRITE_TAG, "Write number '%s' successful.", LOG_STR_ARG(currentNumber->get_log_name()));
            isOk = true;
        }

        m_ctrl.release();
        m_confirmRsp = nullptr;

        if (true == isOk)
        {
            m_writeRetries = 0U;
            snprintf(buf, sizeof(buf), "%s: %g skrivet till pumpen", LOG_STR_ARG(currentNumber->get_log_name()), m_writeValue);
            setWebMessage(buf);

            /* Read all numbers back right away, so the new value shows up without waiting for the 60 s cycle.
             * Also when a read cycle is already running: it may have passed this number, and then the old value
             * would stay for up to a minute (and /rego would say that the write failed). */
            m_currentNumberIndex = 0U;
            m_checkKey           = nullptr;
        }
        else if (MAX_WRITE_RETRIES > m_writeRetries)
        {
            ++m_writeRetries;
            ESP_LOGW(WRITE_TAG, "Write number '%s' retry %u.", LOG_STR_ARG(currentNumber->get_log_name()), m_writeRetries);
            currentNumber->requestWrite(m_writeValue);
        }
        else
        {
            m_writeRetries = 0U;
            ESP_LOGE(WRITE_TAG, "Write number '%s' failed.", LOG_STR_ARG(currentNumber->get_log_name()));
            snprintf(buf, sizeof(buf), "%s: skrivningen misslyckades, inget svar från pumpen", LOG_STR_ARG(currentNumber->get_log_name()));
            setWebMessage(buf);
        }

        m_currentNumberUpdateIndex = m_numberCount;

        /* Pause until next request. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (nullptr != m_confirmRsp)
    {
        /* Wait for the write confirmation. */
        isPending = true;
    }

    return isPending;
#else
    return false;
#endif
}

bool IVTRego6xxCtrl::processSensors()
{
    bool isPending = false;

    /* Is it time to start reading the sensors or reading already in progess? */
    if (((true == m_sensorTimer.isTimerRunning()) && (true == m_sensorTimer.isTimeout())) ||
        (m_sensorCount > m_currentSensorIndex))
    {
        readSensors();
    }

    if (m_sensorCount > m_currentSensorIndex)
    {
        /* Continue reading the sensors. */
        isPending = true;
    }

    return isPending;
}

bool IVTRego6xxCtrl::processBinarySensors()
{
    bool isPending = false;

    /* Is it time to start reading the binary sensors or reading already in progess? */
    if (((true == m_binarySensorTimer.isTimerRunning()) && (true == m_binarySensorTimer.isTimeout())) ||
        (m_binarySensorCount > m_currentBinarySensorIndex))
    {
        readBinarySensors();
    }

    if (m_binarySensorCount > m_currentBinarySensorIndex)
    {
        /* Continue reading the binary sensors. */
        isPending = true;
    }

    return isPending;
}

bool IVTRego6xxCtrl::processTextSensors()
{
    bool isPending = false;

    /* Is it time to start reading the text sensors or reading already in progess? */
    bool isRemoteRefresh = false;

    /* While the web remote is in use, refresh the display often. */
    if ((m_textSensorCount <= m_currentTextSensorIndex) &&
        (nullptr == m_displayRsp))
    {
        uint32_t now = millis();

        if ((true == m_displayRefreshRequested) ||
            ((0 < static_cast<int32_t>(m_remoteUntilMs - now)) && (REMOTE_REFRESH_MS <= (now - m_lastRemoteRefreshMs))))
        {
            m_displayRefreshRequested = false;
            m_lastRemoteRefreshMs     = now;
            isRemoteRefresh           = true;
        }
    }

    if (((true == m_textSensorTimer.isTimerRunning()) && (true == m_textSensorTimer.isTimeout())) ||
        (m_textSensorCount > m_currentTextSensorIndex) ||
        (true == isRemoteRefresh))
    {
        readTextSensors();
    }

    if (m_textSensorCount > m_currentTextSensorIndex)
    {
        /* Continue reading the text sensors. */
        isPending = true;
    }

    return isPending;
}

bool IVTRego6xxCtrl::processNumbers()
{
#ifdef USE_IVT_REGO6XX_NUMBER
    bool isPending = false;

    /* Is it time to start reading the numbers or reading already in progess? */
    if (((true == m_numberTimer.isTimerRunning()) && (true == m_numberTimer.isTimeout())) ||
        (m_numberCount > m_currentNumberIndex))
    {
        readNumbers();
    }

    if (m_numberCount > m_currentNumberIndex)
    {
        /* Continue reading the numbers. */
        isPending = true;
    }

    return isPending;
#else
    return false;
#endif
}

void IVTRego6xxCtrl::readSensors()
{
    bool nextSensor = false;

    /* If no command is pending, request next sensor. */
    if (nullptr == m_rego6xxRsp)
    {
        /* If all sensors are read, start from the beginning. */
        if (m_sensorCount <= m_currentSensorIndex)
        {
            m_currentSensorIndex = 0U;

            /* Start timer for next sensor read immediately to keep the cycle. */
            m_sensorTimer.start(SENSOR_READ_PERIOD);
        }

        {
            IVTRego6xxSensor* currentSensor = m_sensors[m_currentSensorIndex];
            uint8_t           cmdId         = currentSensor->getCmdId();
            uint16_t          addr          = currentSensor->getAddr();

            ESP_LOGI(TAG, "Read sensor '%s' with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentSensor->get_log_name()), cmdId, addr);
            m_rego6xxRsp = m_ctrl.readStd(cmdId, addr);

            if (nullptr == m_rego6xxRsp)
            {
                ESP_LOGE(TAG, "Failed to read sensor '%s' with 0x%02X (cmd id) at 0x%04X!", LOG_STR_ARG(currentSensor->get_log_name()), cmdId, addr);
                nextSensor = true;
            }
        }
    }
    /* Command response received? */
    else if ((true == m_rego6xxRsp->isUsed()) &&
             (false == m_rego6xxRsp->isPending()))
    {
        IVTRego6xxSensor* currentSensor = m_sensors[m_currentSensorIndex];
        ReadCheck         check         = READ_OK;

        if (true == m_rego6xxRsp->isTimeout())
        {
            ESP_LOGW(TAG, "Read sensor '%s' response timeout.", LOG_STR_ARG(currentSensor->get_log_name()));
            noteResponse(false);
        }
        else if (false == m_rego6xxRsp->isValid())
        {
            ESP_LOGW(TAG, "Read sensor '%s' response invalid.", LOG_STR_ARG(currentSensor->get_log_name()));
            noteResponse(false);
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_rego6xxRsp->getDevAddr())
        {
            ESP_LOGW(TAG, "Read sensor '%s' response has wrong destination.", LOG_STR_ARG(currentSensor->get_log_name()));
            noteResponse(false);
        }
        else
        {
            noteResponse(true);

            float         value = m_ctrl.toFloat(m_rego6xxRsp->getValue());
            const int16_t raw   = static_cast<int16_t>(m_rego6xxRsp->getValue() & 0xFFFFU);

            check = checkReading(currentSensor, LOG_STR_ARG(currentSensor->get_log_name()), raw,
                                 m_sensorHasRaw[m_currentSensorIndex], m_sensorRaw[m_currentSensorIndex], CHECK_JUMP_RAW);

            if (READ_OK == check)
            {
                m_sensorRaw[m_currentSensorIndex]    = raw;
                m_sensorHasRaw[m_currentSensorIndex] = true;
                currentSensor->publish_state(value);

                ESP_LOGI(TAG, "Read sensor '%s' successful: %0.2F (0x%06" PRIX32 ")", LOG_STR_ARG(currentSensor->get_log_name()), value, m_rego6xxRsp->getValue());
            }
        }

        m_ctrl.release();
        m_rego6xxRsp = nullptr;

        if (READ_AGAIN == check)
        {
            /* Same sensor again after the pause. */
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            nextSensor = true;
        }
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (true == nextSensor)
    {
        ++m_currentSensorIndex;

        /* Pause until next sensor will be read. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
}

void IVTRego6xxCtrl::readBinarySensors()
{
    bool nextSensor = false;

    /* If no command is pending, request next binary sensor. */
    if (nullptr == m_rego6xxRsp)
    {
        /* If all sensors are read, start from the beginning. */
        if (m_binarySensorCount <= m_currentBinarySensorIndex)
        {
            m_currentBinarySensorIndex = 0U;

            /* Start timer for next binary sensor read immediately to keep the cycle. */
            m_binarySensorTimer.start(BINARY_SENSOR_READ_PERIOD);
        }

        {
            IVTRego6xxBinarySensor* currentBinarySensor = m_binarySensors[m_currentBinarySensorIndex];
            uint8_t                 cmdId               = currentBinarySensor->getCmdId();
            uint16_t                addr                = currentBinarySensor->getAddr();

            ESP_LOGI(TAG, "Read binary sensor '%s' with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentBinarySensor->get_log_name()), cmdId, addr);
            m_rego6xxRsp = m_ctrl.readStd(cmdId, addr);

            if (nullptr == m_rego6xxRsp)
            {
                ESP_LOGE(TAG, "Failed to read binary sensor '%s' with 0x%02X (cmd id) at 0x%04X!", LOG_STR_ARG(currentBinarySensor->get_log_name()), cmdId, addr);
                nextSensor = true;
            }
        }
    }
    /* Command response received? */
    else if ((true == m_rego6xxRsp->isUsed()) &&
             (false == m_rego6xxRsp->isPending()))
    {
        IVTRego6xxBinarySensor* currentBinarySensor = m_binarySensors[m_currentBinarySensorIndex];
        ReadCheck               check               = READ_OK;

        if (true == m_rego6xxRsp->isTimeout())
        {
            ESP_LOGW(TAG, "Read binary sensor '%s' response timeout.", LOG_STR_ARG(currentBinarySensor->get_log_name()));
            noteResponse(false);
        }
        else if (false == m_rego6xxRsp->isValid())
        {
            ESP_LOGW(TAG, "Read binary sensor '%s' response invalid.", LOG_STR_ARG(currentBinarySensor->get_log_name()));
            noteResponse(false);
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_rego6xxRsp->getDevAddr())
        {
            ESP_LOGW(TAG, "Read binary sensor '%s' response has wrong destination.", LOG_STR_ARG(currentBinarySensor->get_log_name()));
            noteResponse(false);
        }
        else
        {
            noteResponse(true);

            bool state = m_ctrl.toBool(m_rego6xxRsp->getValue());

            /* A change must be seen twice in a row, so one disturbed answer cannot raise a false alarm. */
            check = checkReading(currentBinarySensor, LOG_STR_ARG(currentBinarySensor->get_log_name()), (true == state) ? 1 : 0,
                                 currentBinarySensor->has_state(), (true == currentBinarySensor->state) ? 1 : 0, 0);

            if (READ_OK == check)
            {
                currentBinarySensor->publish_state(state);

                ESP_LOGI(TAG, "Read binary sensor '%s' successful: %s (0x%06" PRIX32 ")", LOG_STR_ARG(currentBinarySensor->get_log_name()), (false == state) ? "false" : "true", m_rego6xxRsp->getValue());
            }
        }

        m_ctrl.release();
        m_rego6xxRsp = nullptr;

        if (READ_AGAIN == check)
        {
            /* Same binary sensor again after the pause. */
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            nextSensor = true;
        }
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (true == nextSensor)
    {
        ++m_currentBinarySensorIndex;

        /* Pause until next binary sensor will be read. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
}

void IVTRego6xxCtrl::readTextSensors()
{
    bool nextSensor = false;

    /* If no command is pending, request next text sensor. */
    if (nullptr == m_displayRsp)
    {
        /* If all sensors are read, start from the beginning. */
        if (m_textSensorCount <= m_currentTextSensorIndex)
        {
            m_currentTextSensorIndex = 0U;

            /* Start timer for next text sensor read immediately to keep the cycle. */
            m_textSensorTimer.start(TEXT_SENSOR_READ_PERIOD);
        }

        {
            IVTRego6xxTextSensor* currentTextSensor = m_textSensors[m_currentTextSensorIndex];
            uint8_t               cmdId             = currentTextSensor->getCmdId();
            uint16_t              addr              = currentTextSensor->getAddr();

            ESP_LOGI(TAG, "Read text sensor '%s' with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentTextSensor->get_log_name()), cmdId, addr);
            m_displayRsp = m_ctrl.readDisplay(cmdId, addr);

            if (nullptr == m_displayRsp)
            {
                ESP_LOGE(TAG, "Failed to read text sensor '%s' with 0x%02X (cmd id) at 0x%04X!", LOG_STR_ARG(currentTextSensor->get_log_name()), cmdId, addr);
                nextSensor = true;
            }
        }
    }
    /* Command response received? */
    else if ((true == m_displayRsp->isUsed()) &&
             (false == m_displayRsp->isPending()))
    {
        IVTRego6xxTextSensor* currentTextSensor = m_textSensors[m_currentTextSensorIndex];

        if (true == m_displayRsp->isTimeout())
        {
            ESP_LOGW(TAG, "Read text sensor '%s' response timeout.", LOG_STR_ARG(currentTextSensor->get_log_name()));
            noteResponse(false);
        }
        else if (false == m_displayRsp->isValid())
        {
            ESP_LOGW(TAG, "Read text sensor '%s' response invalid.", LOG_STR_ARG(currentTextSensor->get_log_name()));
            noteResponse(false);
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_displayRsp->getDevAddr())
        {
            ESP_LOGW(TAG, "Read text sensor '%s' response has wrong destination.", LOG_STR_ARG(currentTextSensor->get_log_name()));
            noteResponse(false);
        }
        else
        {
            noteResponse(true);

            String      msg = m_displayRsp->getMsg(); /* encoding: iso-8859-1 */
            std::string msgUtf8;

            iso8859_1_to_utf8(msg.c_str(), msgUtf8);
            currentTextSensor->publish_state(msgUtf8);

            {
                std::lock_guard<std::mutex> lock(m_dataMutex);
                m_textCache[currentTextSensor->getAddr()] = msgUtf8;
            }

            ESP_LOGI(TAG, "Read text sensor '%s' successful.", LOG_STR_ARG(currentTextSensor->get_log_name()));
        }

        m_ctrl.release();
        m_displayRsp = nullptr;

        nextSensor   = true;
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (true == nextSensor)
    {
        ++m_currentTextSensorIndex;

        /* Pause until next binary sensor will be read. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
}

void IVTRego6xxCtrl::readNumbers()
{
#ifdef USE_IVT_REGO6XX_NUMBER
    bool nextSensor = false;

    /* If no command is pending, request next number. */
    if (nullptr == m_rego6xxRsp)
    {
        /* If all numbers are read, start from the beginning. */
        if (m_numberCount <= m_currentNumberIndex)
        {
            m_currentNumberIndex = 0U;

            /* Start timer for next number read immediately to keep the cycle. */
            m_numberTimer.start(NUMBER_READ_PERIOD);
        }

        {
            IVTRego6xxNumber* currentNumber = m_numbers[m_currentNumberIndex];
            uint8_t           cmdId         = currentNumber->getReadCmdId();
            uint16_t          addr          = currentNumber->getAddr();

            ESP_LOGI(TAG, "Read number '%s' with 0x%02X (cmd id) at 0x%04X ...", LOG_STR_ARG(currentNumber->get_log_name()), cmdId, addr);
            m_rego6xxRsp = m_ctrl.readStd(cmdId, addr);

            if (nullptr == m_rego6xxRsp)
            {
                ESP_LOGE(TAG, "Failed to read number '%s' with 0x%02X (cmd id) at 0x%04X!", LOG_STR_ARG(currentNumber->get_log_name()), cmdId, addr);
                nextSensor = true;
            }
        }
    }
    /* Command response received? */
    else if ((true == m_rego6xxRsp->isUsed()) &&
             (false == m_rego6xxRsp->isPending()))
    {
        IVTRego6xxNumber* currentNumber = m_numbers[m_currentNumberIndex];
        ReadCheck         check         = READ_OK;

        if (true == m_rego6xxRsp->isTimeout())
        {
            ESP_LOGW(TAG, "Read number '%s' response timeout.", LOG_STR_ARG(currentNumber->get_log_name()));
            noteResponse(false);
        }
        else if (false == m_rego6xxRsp->isValid())
        {
            ESP_LOGW(TAG, "Read number '%s' response invalid.", LOG_STR_ARG(currentNumber->get_log_name()));
            noteResponse(false);
        }
        else if (Rego6xxCtrl::DEV_ADDR_HOST != m_rego6xxRsp->getDevAddr())
        {
            ESP_LOGW(TAG, "Read number '%s' response has wrong destination.", LOG_STR_ARG(currentNumber->get_log_name()));
            noteResponse(false);
        }
        else
        {
            noteResponse(true);

            float value = currentNumber->fromRaw(m_rego6xxRsp->getValue());

            const int16_t raw = static_cast<int16_t>(m_rego6xxRsp->getValue() & 0xFFFFU);

            /* Settings rarely change: every change is read twice. */
            check = checkReading(currentNumber, LOG_STR_ARG(currentNumber->get_log_name()), raw,
                                 m_numberHasRaw[m_currentNumberIndex], m_numberRaw[m_currentNumberIndex], 0);

            if (READ_OK == check)
            {
                m_numberRaw[m_currentNumberIndex]    = raw;
                m_numberHasRaw[m_currentNumberIndex] = true;
                currentNumber->publish_state(value);

                ESP_LOGI(TAG, "Read number '%s' successful: %0.2F (0x%06" PRIX32 ")", LOG_STR_ARG(currentNumber->get_log_name()), value, m_rego6xxRsp->getValue());
            }
        }

        m_ctrl.release();
        m_rego6xxRsp = nullptr;

        if (READ_AGAIN == check)
        {
            /* Same number again after the pause. */
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            nextSensor = true;
        }
    }
    else
    /* Wait for pending command response. */
    {
        /* Nothing to do */
        ;
    }

    if (true == nextSensor)
    {
        ++m_currentNumberIndex;

        /* Pause until next number will be read. */
        m_pauseTimer.start(REGO6xx_REQ_PAUSE);
    }
#else
#endif
}

static const char* ERROR_TEXTS_SV[] =
{
    "Givare GT1 radiatorretur",
    "Givare GT2 ute",
    "Givare GT3 varmvatten",
    "Givare GT4 shunt",
    "Givare GT5 rum",
    "Givare GT6 kompressor",
    "Givare GT8 värmebärare ut",
    "Givare GT9 värmebärare in",
    "Givare GT10 brine in",
    "Givare GT11 brine ut",
    "Kompressorns motorskydd",
    "Elkassett",
    "Pumpens motorskydd (MB2)",
    "Lågtryckspressostat",
    "Högtryckspressostat",
    "Hög returtemperatur (GT9)",
    "Värmebärare ut max (GT8)",
    "Brine in under gräns (GT10)",
    "Brine ut under gräns (GT11)",
    "Kompressorns överhettning (GT6)",
    "Fel fasföljd",
    "Strömavbrott",
    "För stor temperaturdifferens"
};

void IVTRego6xxCtrl::setCustomSensor(uint8_t idx, sensor::Sensor* sensor)
{
    if (MAX_CUSTOM_SLOTS > idx)
    {
        m_customSlots[idx].sensor = sensor;
    }
}

void IVTRego6xxCtrl::setCustomAddress(uint8_t idx, const std::string& spec)
{
    if (MAX_CUSTOM_SLOTS <= idx)
    {
        return;
    }

    std::lock_guard<std::mutex> lock(m_dataMutex);
    CustomSlot& slot = m_customSlots[idx];
    std::string text;

    /* Remove spaces. */
    for (char c : spec)
    {
        if (' ' != c)
        {
            text += c;
        }
    }

    slot.enabled  = false;
    slot.spec.clear();
    slot.hasValue = false;
    slot.fails    = 0U;

    if (false == text.empty())
    {
        size_t        sep     = text.find(':');
        unsigned long cmdId   = Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG;
        unsigned long addr    = 0UL;
        char*         end     = nullptr;
        std::string   addrStr = text;

        if (std::string::npos != sep)
        {
            cmdId   = strtoul(text.substr(0U, sep).c_str(), &end, 0);
            addrStr = text.substr(sep + 1U);
        }

        end  = nullptr;
        addr = strtoul(addrStr.c_str(), &end, 0);

        if ((nullptr == end) || ('\0' != *end) || (true == addrStr.empty()))
        {
            ESP_LOGW(SCAN_TAG, "Custom slot %u: invalid address '%s'", idx + 1U, spec.c_str());
        }
        else if ((Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG != cmdId) &&
                 (Rego6xxCtrl::CMD_ID_READ_TIMER_REG != cmdId))
        {
            ESP_LOGW(SCAN_TAG, "Custom slot %u: command 0x%02lX refused, only 0x02 and 0x04", idx + 1U, cmdId);
        }
        else if (0xFFFFUL < addr)
        {
            ESP_LOGW(SCAN_TAG, "Custom slot %u: address out of range '%s'", idx + 1U, spec.c_str());
        }
        else
        {
            slot.cmdId   = static_cast<uint8_t>(cmdId);
            slot.addr    = static_cast<uint16_t>(addr);
            slot.enabled = true;

            char specBuf[16];

            if (Rego6xxCtrl::CMD_ID_READ_TIMER_REG == slot.cmdId)
            {
                snprintf(specBuf, sizeof(specBuf), "0x04:0x%04X", slot.addr);
            }
            else
            {
                snprintf(specBuf, sizeof(specBuf), "0x%04X", slot.addr);
            }

            slot.spec = specBuf;

            ESP_LOGI(SCAN_TAG, "Custom slot %u: cmd 0x%02X addr 0x%04X", idx + 1U, slot.cmdId, slot.addr);

            /* Read the new register soon. */
            m_customTimer.stop();
        }
    }

    if ((false == slot.enabled) && (nullptr != slot.sensor))
    {
        slot.sensor->publish_state(NAN);
    }
}

void IVTRego6xxCtrl::setWebMessage(const std::string& msg)
{
    std::lock_guard<std::mutex> lock(m_dataMutex);
    m_webMessage = msg;
}

void IVTRego6xxCtrl::setPeakInfo(bool isOn, uint16_t from, uint16_t to, uint32_t next, bool isRunning)
{
    std::lock_guard<std::mutex> lock(m_dataMutex);

    m_peakKnown   = true;
    m_peakOn      = isOn;
    m_peakFrom    = from;
    m_peakTo      = to;
    m_peakNext    = next;
    m_peakRunning = isRunning;
}

void IVTRego6xxCtrl::webRequestPeak(bool isOn, uint16_t from, uint16_t to)
{
    this->defer([this, isOn, from, to]() {
        if (m_peakSetter)
        {
            m_peakSetter(isOn, from, to);
            setWebMessage((true == isOn) ? "Tid för varmvattenspets sparad" : "Pumpen väljer själv tid för varmvattenspetsen");
        }
    });
}

void IVTRego6xxCtrl::webRequestAdd(const std::string& spec)
{
    this->defer([this, spec]() {
        std::string reg;
        int         freeIdx = -1;

        if (false == rego_normalize_reg(spec, reg))
        {
            setWebMessage("Ogiltig adress: " + spec);
            return;
        }

        for (uint8_t idx = 0U; idx < MAX_CUSTOM_SLOTS; ++idx)
        {
            /* Only slots which are configured in YAML. */
            if (nullptr == m_customSlots[idx].sensor)
            {
                continue;
            }

            if (m_customSlots[idx].spec == reg)
            {
                setWebMessage(reg + " finns redan i Custom reg " + std::to_string(idx + 1U));
                return;
            }

            if ((0 > freeIdx) && (true == m_customSlots[idx].spec.empty()))
            {
                freeIdx = idx;
            }
        }

        if (0 > freeIdx)
        {
            setWebMessage("Alla platser är upptagna. Ta bort ett register först.");
            return;
        }

        if (m_specSetter)
        {
            m_specSetter(static_cast<uint8_t>(freeIdx), reg);
        }
        else
        {
            setCustomAddress(static_cast<uint8_t>(freeIdx), reg);
        }

        setWebMessage(reg + " tillagd i Custom reg " + std::to_string(freeIdx + 1));
    });
}

void IVTRego6xxCtrl::webRequestRemove(uint8_t idx)
{
    this->defer([this, idx]() {
        if (MAX_CUSTOM_SLOTS <= idx)
        {
            return;
        }

        std::string old = m_customSlots[idx].spec;

        if (m_specSetter)
        {
            m_specSetter(idx, "");
        }
        else
        {
            setCustomAddress(idx, "");
        }

        setWebMessage((old.empty() ? std::string("Plats") : old) + " borttagen från Custom reg " + std::to_string(idx + 1U));
    });
}

void IVTRego6xxCtrl::searchAddHit(uint16_t ram, uint16_t value, const char* form)
{
    std::lock_guard<std::mutex> lock(m_dataMutex);

    ESP_LOGI(SEARCH_TAG, "Träff: %u (0x%04X) på RAM 0x%04X, %s", value, value, ram, form);

    if (MAX_SEARCH_HITS > m_searchHits.size())
    {
        m_searchHits.push_back({ ram, value, form });
    }
}

/* Check one 16-bit word read at an even RAM address (high byte at ram, low byte at ram + 1, as the 8051 stores it),
 * and the word that straddles it and the previous one (starting at ram - 1). Both byte orders are checked. */
void IVTRego6xxCtrl::searchMatch(uint16_t ram, uint16_t word)
{
    uint16_t swapped = static_cast<uint16_t>((word << 8U) | (word >> 8U));

    for (uint16_t v : m_searchValues)
    {
        if (word == v)
        {
            searchAddHit(ram, v, "16 bit");
        }

        if ((swapped == v) && (swapped != word))
        {
            searchAddHit(ram, v, "16 bit, omvänd byteordning");
        }

        if (0 <= m_searchPrev)
        {
            uint8_t  prevLow = static_cast<uint8_t>(m_searchPrev & 0xFF);
            uint8_t  curHigh = static_cast<uint8_t>(word >> 8U);
            uint16_t oddBe   = static_cast<uint16_t>((prevLow << 8U) | curHigh);
            uint16_t oddLe   = static_cast<uint16_t>((curHigh << 8U) | prevLow);

            if (oddBe == v)
            {
                searchAddHit(static_cast<uint16_t>(ram - 1U), v, "16 bit, udda adress");
            }

            if ((oddLe == v) && (oddLe != oddBe))
            {
                searchAddHit(static_cast<uint16_t>(ram - 1U), v, "16 bit, udda adress, omvänd byteordning");
            }
        }
    }
}

void IVTRego6xxCtrl::webRequestSearch(const std::vector<uint16_t>& values, uint16_t ramFrom, uint16_t ramTo, bool follow)
{
    this->defer([this, values, ramFrom, ramTo, follow]() {
        if ((false == follow) && (true == values.empty()))
        {
            if (true == m_searchActive)
            {
                m_searchActive = false;
                ESP_LOGI(SEARCH_TAG, "Sökning stoppad vid RAM 0x%04X.", m_searchPos);
                setWebMessage("Sökning stoppad");
            }
            return;
        }

        if ((true == m_searchActive) || (true == m_searchRequested))
        {
            setWebMessage("En sökning pågår redan");
            return;
        }

        uint16_t from = static_cast<uint16_t>(ramFrom & 0x7FFEU);
        uint16_t to   = static_cast<uint16_t>(ramTo & 0x7FFEU);

        if (to < from)
        {
            setWebMessage("Sökning: slutadressen är före startadressen");
            return;
        }

        if ((true == follow) && (nullptr == m_restartSensor))
        {
            setWebMessage("Sökning: återstartstimerns sensor saknas");
            return;
        }

        m_searchFollow     = follow;
        m_searchFollowWait = false;
        m_searchValues.assign(values.begin(), values.begin() + std::min(values.size(), MAX_SEARCH_VALUES));
        m_searchFrom      = from;
        m_searchTo        = to;
        m_searchPos       = from;
        m_searchDone      = 0U;
        m_searchRequested = true;
        setWebMessage(follow ? "Sökning efter återstartstimern startar…" : "Sökning startar…");
    });
}

void IVTRego6xxCtrl::setWebAccessAuth(const char* username, const char* password)
{
#if defined(USE_WEBSERVER) && defined(USE_ESP32)
    RegoWebHandler::setAccessAuth(username, password);
#else
    (void)username;
    (void)password;
#endif
}

void IVTRego6xxCtrl::setRestartTimerSensor(sensor::Sensor* sensor)
{
    m_restartSensor = sensor;

    if (nullptr != sensor)
    {
        sensor->add_on_state_callback([this](float minutes) {
            m_restartLastSec = minutes * 60.0f;
            m_restartLastMs  = millis();
        });
    }
}

int32_t IVTRego6xxCtrl::followSecondsLeft() const
{
    if (true == std::isnan(m_restartLastSec))
    {
        return -1;
    }

    /* The timer counts down one per second; extrapolate from the last reading. */
    int32_t left = static_cast<int32_t>(m_restartLastSec + 0.5f) - static_cast<int32_t>((millis() - m_restartLastMs) / 1000U);

    return (0 > left) ? 0 : left;
}

/* Follow mode: the restart timer the pump really counts is not 0x04:0x0002 (writes there are ignored, the
 * register looks like a copy). Look for words that track it: seconds left, tenths of seconds left, or
 * seconds since the reload (900 s on 3.04). Small windows allow for read delay. Both byte orders and odd
 * addresses are checked, as in searchMatch(). The copy at RAM 0x1AF0 itself should show up as a hit. */
void IVTRego6xxCtrl::searchFollowCheck(uint16_t ram, uint16_t value, int32_t secLeft, bool swapped, bool odd)
{
    int32_t v = static_cast<int32_t>(value);

    if (3 >= std::abs(v - secLeft))
    {
        searchAddHit(ram, value, odd ? (swapped ? "s kvar, udda, omvänd" : "s kvar, udda") : (swapped ? "s kvar, omvänd" : "s kvar"));
    }

    if (30 >= std::abs(v - (secLeft * 10)))
    {
        searchAddHit(ram, value, odd ? (swapped ? "1/10 s kvar, udda, omvänd" : "1/10 s kvar, udda") : (swapped ? "1/10 s kvar, omvänd" : "1/10 s kvar"));
    }

    if (3 >= std::abs(v - (FOLLOW_RELOAD_S - secLeft)))
    {
        searchAddHit(ram, value, odd ? (swapped ? "s sedan start, udda, omvänd" : "s sedan start, udda") : (swapped ? "s sedan start, omvänd" : "s sedan start"));
    }
}

void IVTRego6xxCtrl::searchMatchFollow(uint16_t ram, uint16_t word, int32_t secLeft)
{
    uint16_t swapped = static_cast<uint16_t>((word << 8U) | (word >> 8U));

    searchFollowCheck(ram, word, secLeft, false, false);

    if (swapped != word)
    {
        searchFollowCheck(ram, swapped, secLeft, true, false);
    }

    if (0 <= m_searchPrev)
    {
        uint8_t  prevLow = static_cast<uint8_t>(m_searchPrev & 0xFF);
        uint8_t  curHigh = static_cast<uint8_t>(word >> 8U);
        uint16_t oddBe   = static_cast<uint16_t>((prevLow << 8U) | curHigh);
        uint16_t oddLe   = static_cast<uint16_t>((curHigh << 8U) | prevLow);

        searchFollowCheck(static_cast<uint16_t>(ram - 1U), oddBe, secLeft, false, true);

        if (oddLe != oddBe)
        {
            searchFollowCheck(static_cast<uint16_t>(ram - 1U), oddLe, secLeft, true, true);
        }
    }
}

void IVTRego6xxCtrl::webRequestScan(uint8_t cmdId, uint16_t startAddr, uint16_t endAddr)
{
    this->defer([this, cmdId, startAddr, endAddr]() {
        requestScan(cmdId, startAddr, endAddr);
        setWebMessage("Skanning startad");
    });
}

void IVTRego6xxCtrl::webRequestBaseline()
{
    this->defer([this]() {
        clearScanBaseline();
        setWebMessage("Utgångsläge rensat. Nästa skanning blir nytt utgångsläge.");
    });
}

void IVTRego6xxCtrl::webRequestSetNumber(uint16_t addr, float value)
{
#ifdef USE_IVT_REGO6XX_NUMBER
    this->defer([this, addr, value]() {
        for (size_t idx = 0U; idx < m_numberCount; ++idx)
        {
            IVTRego6xxNumber* number = m_numbers[idx];

            /* Only system registers (0x02/0x03) are on the web page; other commands can reuse the same address. */
            if ((number->getAddr() == addr) && (Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG == number->getReadCmdId()))
            {
                ESP_LOGI(WRITE_TAG, "Webbsidan begär '%s' = %g (0x%04X)", LOG_STR_ARG(number->get_log_name()), value, addr);

                auto call = number->make_call();
                call.set_value(value);
                call.perform();

                char buf[64];
                snprintf(buf, sizeof(buf), "Värde %.1f skickat till 0x%04X", value, addr);
                setWebMessage(buf);
                return;
            }
        }

        ESP_LOGW(WRITE_TAG, "Webbsidan begär 0x%04X, men det registret går inte att ändra", addr);
        setWebMessage("Registret går inte att ändra");
    });
#else
    (void)addr;
    (void)value;
#endif
}

void IVTRego6xxCtrl::requestClockSync(uint8_t mode)
{
    this->defer([this, mode]() {
        if ((TOOL_CLOCK == m_toolJob) || (true == m_clockRequested))
        {
            if (CLOCK_FORCE == mode)
            {
                setWebMessage("Klocksynk pågår redan");
            }
            return;
        }

        if (!m_timeSource)
        {
            ESP_LOGW(CLK_TAG, "Ingen tidskälla konfigurerad.");
            return;
        }

        m_clockMode      = mode;
        m_clockRequested = true;

        if (CLOCK_FORCE == mode)
        {
            m_remoteUntilMs = millis() + REMOTE_ACTIVE_MS;
            setWebMessage("Klocksynk startar…");
        }
    });
}

/* Local date/time as plain seconds since 1970-01-01, without any time zone handling (H. Hinnant's algorithm). */
static int64_t clkDaysFromCivil(int y, int m, int d)
{
    y -= (m <= 2) ? 1 : 0;
    const int64_t era = ((y >= 0) ? y : (y - 399)) / 400;
    const int64_t yoe = y - era * 400;
    const int64_t doy = (153 * (m + ((m > 2) ? -3 : 9)) + 2) / 5 + d - 1;
    const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void clkCivilFromDays(int64_t z, int& y, int& m, int& d)
{
    z += 719468;
    const int64_t era = ((z >= 0) ? z : (z - 146096)) / 146097;
    const int64_t doe = z - era * 146097;
    const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int64_t mp  = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>((mp < 10) ? (mp + 3) : (mp - 9));
    y = static_cast<int>(yoe + era * 400 + ((m <= 2) ? 1 : 0));
}

static int64_t clkLocalSeconds(int y, int mo, int d, int h, int mi, int s)
{
    return clkDaysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + s;
}

bool IVTRego6xxCtrl::clkNow(std::tm& now, int64_t& epoch)
{
    if ((!m_timeSource) || (false == m_timeSource(now)))
    {
        return false;
    }

    epoch = clkLocalSeconds(now.tm_year + 1900, now.tm_mon + 1, now.tm_mday, now.tm_hour, now.tm_min, now.tm_sec);
    return true;
}

static int clkBcd(uint8_t v)
{
    return ((v >> 4) & 0x0F) * 10 + (v & 0x0F);
}

bool IVTRego6xxCtrl::clkRtcEpoch(int64_t& epoch) const
{
    int ss = clkBcd(m_clkRtc[0]);
    int mi = clkBcd(m_clkRtc[1]);
    int hh = clkBcd(m_clkRtc[2]);
    int dd = clkBcd(m_clkRtc[3]);
    int mo = clkBcd(m_clkRtc[4]);
    int yy = clkBcd(m_clkRtc[6]);

    if ((59 < ss) || (59 < mi) || (23 < hh) || (1 > dd) || (31 < dd) || (1 > mo) || (12 < mo))
    {
        return false;
    }

    epoch = clkLocalSeconds(2000 + yy, mo, dd, hh, mi, ss);
    return true;
}

bool IVTRego6xxCtrl::clkRow(uint8_t row, const char* text) const
{
    return (4U > row) && (std::string::npos != m_clkRows[row].find(text));
}

/* Parse the frozen time on display row 2: "YYMMDD HH:MM:SS". vals = yy, mm, dd, hh, mi, ss. */
bool IVTRego6xxCtrl::clkParseRow(int* vals) const
{
    const std::string& r = m_clkRows[1];
    size_t pos = r.find_first_of("0123456789");

    if (std::string::npos == pos)
    {
        return false;
    }

    if (6 != sscanf(r.c_str() + pos, "%2d%2d%2d %2d:%2d:%2d", &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5]))
    {
        return false;
    }

    return true;
}

void IVTRego6xxCtrl::clkDo(std::initializer_list<std::pair<uint16_t, uint32_t>> ops, uint32_t settleMs)
{
    m_clkOps.assign(ops.begin(), ops.end());
    m_clkSettleMs = settleMs;
    m_clkReadIdx  = 0U;
    m_clkIo       = (true == m_clkOps.empty()) ? CLK_IO_SETTLE : CLK_IO_WRITE;
    m_clkWaitUntil = millis() + settleMs;
}

void IVTRego6xxCtrl::clkAbort(const char* reason)
{
    ESP_LOGW(CLK_TAG, "Klocksynk avbruten: %s", reason);
    ESP_LOGW(CLK_TAG, "Display: [%s] [%s] [%s] [%s]", m_clkRows[0].c_str(), m_clkRows[1].c_str(), m_clkRows[2].c_str(), m_clkRows[3].c_str());
    setWebMessage(std::string("Klocksynk avbruten: ") + reason);

    /* Leave edit mode without saving, back to the start screen, back to KUND1. */
    if (true == m_clkInEdit)
    {
        clkDo({ { CLK_KEY_LEFT, 1U },
                { static_cast<uint16_t>(KEY_CMD07_FLAG | CLK_REG_MENU), CLK_MENU_ROOT },
                { CLK_REG_ACCESS, 1U } }, 500U);
    }
    else
    {
        clkDo({ { static_cast<uint16_t>(KEY_CMD07_FLAG | CLK_REG_MENU), CLK_MENU_ROOT },
                { CLK_REG_ACCESS, 1U } }, 500U);
    }

    m_clkInEdit = false;
    m_clkPhase  = CLK_P_ABORTED;
}

void IVTRego6xxCtrl::clkFinish(const std::string& msg, bool toWeb)
{
    ESP_LOGI(CLK_TAG, "%s", msg.c_str());

    if (true == toWeb)
    {
        setWebMessage(msg);
    }

    m_toolJob                 = TOOL_NONE;
    m_clkIo                   = CLK_IO_IDLE;
    m_displayRefreshRequested = true;
}

bool IVTRego6xxCtrl::processClock()
{
    /* ---------- I/O ---------- */
    if (CLK_IO_WRITE == m_clkIo)
    {
        if (nullptr == m_toolConfirmRsp)
        {
            uint16_t qAddr = m_clkOps.front().first;
            uint8_t  qCmd  = Rego6xxCtrl::CMD_ID_WRITE_FRONT_PANEL;

            if (0U != (qAddr & KEY_CMD07_FLAG))
            {
                qCmd  = Rego6xxCtrl::CMD_ID_WRITE_REG_1B61;
                qAddr = static_cast<uint16_t>(qAddr & ~KEY_CMD07_FLAG);
            }

            m_toolConfirmRsp = m_ctrl.writeStd(qCmd, qAddr, m_clkOps.front().second);
            /* nullptr = bus busy, try again next round. */
        }
        else if ((true == m_toolConfirmRsp->isUsed()) && (false == m_toolConfirmRsp->isPending()))
        {
            bool ok = (false == m_toolConfirmRsp->isTimeout()) && (true == m_toolConfirmRsp->isValid()) &&
                      (Rego6xxCtrl::DEV_ADDR_HOST == m_toolConfirmRsp->getDevAddr());

            ESP_LOGD(CLK_TAG, "Skriv 0x%04X = 0x%06X %s", m_clkOps.front().first, static_cast<unsigned>(m_clkOps.front().second), ok ? "ok" : "FEL");
            m_ctrl.release();
            m_toolConfirmRsp = nullptr;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);

            if (false == ok)
            {
                m_clkOps.clear();
                m_clkIo = CLK_IO_IDLE;

                if (CLK_P_ABORTED != m_clkPhase)
                {
                    clkAbort("pumpen bekräftade inte en skrivning");
                }
                else
                {
                    clkFinish("Klocksynk avbruten.");
                }
                return (TOOL_NONE != m_toolJob);
            }

            m_clkOps.erase(m_clkOps.begin());

            if (true == m_clkOps.empty())
            {
                m_clkIo        = CLK_IO_SETTLE;
                m_clkWaitUntil = millis() + m_clkSettleMs;
            }
        }
        return true;
    }

    if (CLK_IO_SETTLE == m_clkIo)
    {
        if (0 <= static_cast<int32_t>(millis() - m_clkWaitUntil))
        {
            m_clkReadIdx = 0U;
            m_clkIo      = CLK_IO_ROWS;
        }
        return true;
    }

    if (CLK_IO_ROWS == m_clkIo)
    {
        if (nullptr == m_toolDisplayRsp)
        {
            m_toolDisplayRsp = m_ctrl.readDisplay(Rego6xxCtrl::CMD_ID_READ_DISPLAY, m_clkReadIdx);
        }
        else if ((true == m_toolDisplayRsp->isUsed()) && (false == m_toolDisplayRsp->isPending()))
        {
            if ((false == m_toolDisplayRsp->isTimeout()) && (true == m_toolDisplayRsp->isValid()) &&
                (Rego6xxCtrl::DEV_ADDR_HOST == m_toolDisplayRsp->getDevAddr()))
            {
                String msg = m_toolDisplayRsp->getMsg();
                std::string utf8;

                iso8859_1_to_utf8(msg.c_str(), utf8);
                m_clkRows[m_clkReadIdx] = utf8;

                {
                    std::lock_guard<std::mutex> lock(m_dataMutex);
                    m_textCache[m_clkReadIdx] = utf8;
                }
            }
            else
            {
                m_clkRows[m_clkReadIdx].clear();
            }

            m_ctrl.release();
            m_toolDisplayRsp = nullptr;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);

            if (3U <= m_clkReadIdx)
            {
                ESP_LOGD(CLK_TAG, "Display: [%s] [%s] [%s] [%s]", m_clkRows[0].c_str(), m_clkRows[1].c_str(), m_clkRows[2].c_str(), m_clkRows[3].c_str());
                m_clkIo = CLK_IO_IDLE;
            }
            else
            {
                ++m_clkReadIdx;
            }
        }
        return true;
    }

    if (CLK_IO_RTC == m_clkIo)
    {
        if (nullptr == m_toolStdRsp)
        {
            m_toolStdRsp = m_ctrl.readStd(Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG, static_cast<uint16_t>(CLK_RTC_FIRST + m_clkReadIdx));
        }
        else if ((true == m_toolStdRsp->isUsed()) && (false == m_toolStdRsp->isPending()))
        {
            bool ok = (false == m_toolStdRsp->isTimeout()) && (true == m_toolStdRsp->isValid()) &&
                      (Rego6xxCtrl::DEV_ADDR_HOST == m_toolStdRsp->getDevAddr());

            m_clkRtc[m_clkReadIdx] = static_cast<uint8_t>(m_toolStdRsp->getValue() & 0xFFU);
            m_ctrl.release();
            m_toolStdRsp = nullptr;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);

            if (false == ok)
            {
                m_clkIo = CLK_IO_IDLE;
                m_clkPhase = CLK_P_ABORTED;
                clkFinish("Klocksynk avbruten: kunde inte läsa pumpens klocka.");
                return false;
            }

            if (6U <= m_clkReadIdx)
            {
                m_clkIo = CLK_IO_IDLE;
            }
            else
            {
                ++m_clkReadIdx;
            }
        }
        return true;
    }

    /* ---------- Phase logic (I/O idle) ---------- */
    if ((CLK_P_ABORTED != m_clkPhase) && (CLK_P_VERIFY != m_clkPhase) &&
        (0 <= static_cast<int32_t>(millis() - m_clkDeadline)))
    {
        clkAbort("tog för lång tid");
        return true;
    }

    std::tm now   = {};
    int64_t nowEp = 0;

    switch (m_clkPhase)
    {
    case CLK_P_START:
        if (false == clkNow(now, nowEp))
        {
            clkFinish("Klocksynk: ESP:n har ingen giltig tid ännu.", CLOCK_FORCE == m_clockMode);
            return false;
        }
        m_clkReadIdx = 0U;
        m_clkIo      = CLK_IO_RTC;
        m_clkPhase   = CLK_P_CHECK;
        break;

    case CLK_P_CHECK:
    {
        int64_t pumpEp = 0;

        if ((false == clkNow(now, nowEp)) || (false == clkRtcEpoch(pumpEp)))
        {
            clkFinish("Klocksynk avbruten: ogiltig tid.", CLOCK_FORCE == m_clockMode);
            return false;
        }

        m_clkOffsetBefore = static_cast<long>(pumpEp - nowEp);

        if (nullptr != m_clockOffsetSensor)
        {
            m_clockOffsetSensor->publish_state(static_cast<float>(m_clkOffsetBefore));
        }

        if (CLOCK_CHECK == m_clockMode)
        {
            clkFinish("Pumpens klocka avviker " + std::to_string(m_clkOffsetBefore) + " s.", false);
            return false;
        }

        if ((CLOCK_AUTO == m_clockMode) && (CLK_MAX_OFFSET_S > labs(m_clkOffsetBefore)))
        {
            clkFinish("Klocksynk behövs inte: pumpen avviker " + std::to_string(m_clkOffsetBefore) + " s (gräns " +
                      std::to_string(CLK_MAX_OFFSET_S) + " s).", false);
            return false;
        }

        ESP_LOGI(CLK_TAG, "Pumpens klocka avviker %+ld s, ställer om.", m_clkOffsetBefore);

        /* Save at a whole minute, with at least 45 s for the editing (six fields take about 15-25 s). */
        m_clkTargetEpoch = (nowEp / 60) * 60 + ((15 > now.tm_sec) ? 60 : 120);
        {
            int     y = 0;
            int     mo = 0;
            int     d = 0;
            int64_t secOfDay = m_clkTargetEpoch % 86400;

            clkCivilFromDays(m_clkTargetEpoch / 86400, y, mo, d);
            m_clkTarget[0] = y % 100;
            m_clkTarget[1] = mo;
            m_clkTarget[2] = d;
            m_clkTarget[3] = static_cast<int>(secOfDay / 3600);
            m_clkTarget[4] = static_cast<int>((secOfDay / 60) % 60);
            m_clkTarget[5] = 0;
        }
        ESP_LOGI(CLK_TAG, "Mål: %02d%02d%02d %02d:%02d:%02d (ESP-tid nu %02d:%02d:%02d)", m_clkTarget[0], m_clkTarget[1], m_clkTarget[2],
                 m_clkTarget[3], m_clkTarget[4], m_clkTarget[5], now.tm_hour, now.tm_min, now.tm_sec);

        clkDo({ { static_cast<uint16_t>(KEY_CMD07_FLAG | CLK_REG_TIMEOUT), 0x0708U },
                { CLK_REG_ACCESS, 2U },
                { static_cast<uint16_t>(KEY_CMD07_FLAG | CLK_REG_MENU), CLK_MENU_10 } }, 1200U);
        m_clkPhase = CLK_P_ENTERED;
        break;
    }

    case CLK_P_ENTERED:
        if ((false == clkRow(1, "Klocka")) && (false == clkRow(0, "Klocka")))
        {
            clkAbort("kom inte till meny 10");
            break;
        }
        clkDo({ { CLK_KEY_RIGHT, 1U } }, 900U); /* select */
        m_clkPhase = CLK_P_SELECTED;
        break;

    case CLK_P_SELECTED:
        if ((false == clkRow(0, "klocka")) || (false == clkRow(3, "ndra")))
        {
            clkAbort("kom inte till Inställning klocka");
            break;
        }
        clkDo({ { CLK_KEY_RIGHT, 1U } }, 900U); /* change */
        m_clkPhase = CLK_P_EDIT;
        break;

    case CLK_P_EDIT:
        if ((false == clkRow(3, "Avbryt")) || (false == clkRow(2, "^")))
        {
            clkAbort("kom inte till redigeringsläget");
            break;
        }
        m_clkInEdit = true;
        m_clkField  = 0U;
        m_clkTries  = 0U;
        m_clkPhase  = CLK_P_FIELD;
        break;

    case CLK_P_FIELD:
    {
        int vals[6] = {0};

        if ((false == clkParseRow(vals)) || (false == clkRow(3, "Avbryt")))
        {
            clkAbort("kunde inte läsa tiden på displayen");
            break;
        }

        int diff = m_clkTarget[m_clkField] - vals[m_clkField];

        if (0 == diff)
        {
            ESP_LOGI(CLK_TAG, "Fält %u = %02d klart.", m_clkField + 1U, vals[m_clkField]);
            clkDo({ { CLK_KEY_RIGHT, 1U } }, 700U); /* -> next field / Spara */
            m_clkTries = 0U;
            ++m_clkField;

            if (6U <= m_clkField)
            {
                m_clkPhase = CLK_P_SAVEREADY;
            }
            break;
        }

        if (8U <= m_clkTries)
        {
            clkAbort("fältet gick inte att ställa");
            break;
        }
        ++m_clkTries;

        int      steps = (0 < diff) ? diff : -diff;
        uint32_t dir   = (0 < diff) ? 0x000001U : 0x1FFFFFU;

        if (15 < steps)
        {
            steps = 15;
        }

        ESP_LOGI(CLK_TAG, "Fält %u: %02d -> %02d, vrider %d steg.", m_clkField + 1U, vals[m_clkField], m_clkTarget[m_clkField], (0 < diff) ? steps : -steps);
        m_clkOps.clear();
        for (int i = 0; i < steps; ++i)
        {
            m_clkOps.push_back(std::make_pair(CLK_KEY_WHEEL, dir));
        }
        m_clkSettleMs = 700U;
        m_clkReadIdx  = 0U;
        m_clkIo       = CLK_IO_WRITE;
        break;
    }

    case CLK_P_SAVEREADY:
    {
        int vals[6] = {0};

        if ((false == clkRow(3, "Spara")) || (false == clkParseRow(vals)))
        {
            clkAbort("Spara visades inte");
            break;
        }

        for (uint8_t i = 0U; i < 6U; ++i)
        {
            if (vals[i] != m_clkTarget[i])
            {
                clkAbort("tiden på displayen stämmer inte med målet");
                return true;
            }
        }

        ESP_LOGI(CLK_TAG, "Väntar på hel minut för att spara.");
        m_clkPhase = CLK_P_WAIT;
        break;
    }

    case CLK_P_WAIT:
        if (false == clkNow(now, nowEp))
        {
            clkAbort("tappade tiden");
            break;
        }

        if (nowEp > (m_clkTargetEpoch + 1))
        {
            clkAbort("missade minuten");
            break;
        }

        if (nowEp >= m_clkTargetEpoch)
        {
            ESP_LOGI(CLK_TAG, "Sparar (ESP-tid %02d:%02d:%02d).", now.tm_hour, now.tm_min, now.tm_sec);
            clkDo({ { CLK_KEY_RIGHT, 1U } }, 2500U); /* Spara */
            m_clkInEdit = false;
            m_clkPhase  = CLK_P_SAVED;
        }
        break;

    case CLK_P_SAVED:
        if ((false == clkRow(0, "klocka")) || (false == clkRow(3, "ndra")))
        {
            ESP_LOGW(CLK_TAG, "Oväntad display efter Spara: [%s] [%s]", m_clkRows[0].c_str(), m_clkRows[3].c_str());
        }
        clkDo({ { static_cast<uint16_t>(KEY_CMD07_FLAG | CLK_REG_MENU), CLK_MENU_ROOT },
                { CLK_REG_ACCESS, 1U } }, 3000U);
        m_clkPhase = CLK_P_EXITED;
        break;

    case CLK_P_EXITED:
        m_clkReadIdx = 0U;
        m_clkIo      = CLK_IO_RTC;
        m_clkPhase   = CLK_P_VERIFY;
        break;

    case CLK_P_VERIFY:
    {
        int64_t pumpEp = 0;

        if ((false == clkNow(now, nowEp)) || (false == clkRtcEpoch(pumpEp)))
        {
            clkFinish("Klocksynk klar, men kontrolläsningen misslyckades.");
            return false;
        }

        long after = static_cast<long>(pumpEp - nowEp);

        if (nullptr != m_clockOffsetSensor)
        {
            m_clockOffsetSensor->publish_state(static_cast<float>(after));
        }

        clkFinish("Klocksynk klar: " + std::to_string(m_clkOffsetBefore) + " s -> " + std::to_string(after) + " s.");
        return false;
    }

    case CLK_P_ABORTED:
    default:
        clkFinish("Klocksynk avbruten.");
        return false;
    }

    return (TOOL_NONE != m_toolJob);
}

void IVTRego6xxCtrl::webRequestKey(const std::string& key)
{
    this->defer([this, key]() {
        /* Front panel key registers (cmd 0x01), see rago600 protocol description. The power key (0x0008) is deliberately not exposed. */
        static const uint16_t KEY_LEFT   = 0x0009U;
        static const uint16_t KEY_MIDDLE = 0x000AU;
        static const uint16_t KEY_RIGHT  = 0x000BU;
        static const uint16_t KEY_WHEEL  = 0x0044U;
        static const uint32_t WHEEL_CW   = 0x000001U;
        static const uint32_t WHEEL_CCW  = 0x1FFFFFU; /* -1 in 21 bit */
        /* Access level, front panel register 0x0038 (cmd 0x01): 1 = KUND1, 2 = KUND2.
         * Found in the rego600_reverseEngineer simulator (manicken), which runs the original firmware.
         * 1 = KUND1, 2 = KUND2, 4 = Service (verified on Rego637 firmware 3.04), 8 = Fabrik (accepted only while the version screen is shown, verified on 3.04). */
        static const uint16_t ACCESS_REG = 0x0038U;
        uint16_t              addr       = 0U;
        uint32_t              value      = 1U;

        if ("left" == key)            { addr = KEY_LEFT; }
        else if ("middle" == key)     { addr = KEY_MIDDLE; }
        else if ("right" == key)      { addr = KEY_RIGHT; }
        else if ("wheel_right" == key){ addr = KEY_WHEEL; value = WHEEL_CW; }
        else if ("wheel_left" == key) { addr = KEY_WHEEL; value = WHEEL_CCW; }
        else if ("access_k1" == key)  { addr = ACCESS_REG; value = 1U; }
        else if (("access_k2" == key) || ("access_service" == key) || ("access_factory" == key))
        {
            /* KUND2 / Service: the DisplayTimeout (cmd 0x07, register 0x0028) must be loaded first (default 0x0708,
             * about 30 min), otherwise the level falls back to KUND1 after about a second. Verified on this pump. */
            uint32_t level = ("access_k2" == key) ? 2U : (("access_service" == key) ? 4U : 8U);

            if (MAX_KEY_QUEUE < (m_keyQueue.size() + 2U))
            {
                setWebMessage("Vänta, knappkön är full");
                return;
            }

            m_keyQueue.push_back(std::make_pair(static_cast<uint16_t>(KEY_CMD07_FLAG | 0x0028U), 0x0708U));
            m_keyQueue.push_back(std::make_pair(ACCESS_REG, level));
            m_remoteUntilMs = millis() + REMOTE_ACTIVE_MS;
            ESP_LOGI(KEY_TAG, "Webbsidan: behörighet %s.", (2U == level) ? "KUND2" : ((4U == level) ? "Service" : "Fabrik"));
            return;
        }
        else
        {
            setWebMessage("Okänd knapp");
            return;
        }

        m_remoteUntilMs = millis() + REMOTE_ACTIVE_MS;

        if (MAX_KEY_QUEUE <= m_keyQueue.size())
        {
            setWebMessage("Vänta, knappkön är full");
            return;
        }

        m_keyQueue.push_back(std::make_pair(addr, value));
        ESP_LOGI(KEY_TAG, "Webbsidan: knapp '%s' köad.", key.c_str());
    });
}

void IVTRego6xxCtrl::webRequestFastRestart()
{
    this->defer([this]() {
#ifdef USE_IVT_REGO6XX_BUTTON
        for (size_t idx = 0U; idx < m_buttonCount; ++idx)
        {
            IVTRego6xxButton* button = m_buttons[idx];

            if ((Rego6xxCtrl::CMD_ID_WRITE_TIMER_REG == button->getCmdId()) && (FAST_RESTART_ADDR == button->getAddr()))
            {
                ESP_LOGI(WRITE_TAG, "Webbsidan begär snabbåterstart");
                button->press();
                setWebMessage("Snabbåterstart begärd…");
                return;
            }
        }
#endif
        setWebMessage("Snabbåterstart finns inte i den här konfigurationen");
    });
}

void IVTRego6xxCtrl::webRequestHistory()
{
    this->defer([this]() {
        requestErrorHistory();
        setWebMessage("Läser larmhistorik...");
    });
}

static void jsonEscape(const std::string& in, std::string& out)
{
    for (char c : in)
    {
        switch (c)
        {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        default:
            if (static_cast<unsigned char>(c) >= 0x20U)
            {
                out += c;
            }
            break;
        }
    }
}

std::string IVTRego6xxCtrl::buildWebJson()
{
    std::lock_guard<std::mutex> lock(m_dataMutex);
    std::string json;
    char        buf[96];

    json.reserve(512U + (m_scanLast.size() * 40U));
    json += "{\"custom\":[";

    bool first = true;

    for (uint8_t idx = 0U; idx < MAX_CUSTOM_SLOTS; ++idx)
    {
        const CustomSlot& slot = m_customSlots[idx];

        /* Only slots which are configured in YAML. */
        if (nullptr == slot.sensor)
        {
            continue;
        }

        if (false == first)
        {
            json += ",";
        }

        first = false;
        snprintf(buf, sizeof(buf), "{\"slot\":%u,\"spec\":\"", idx + 1U);
        json += buf;
        jsonEscape(slot.spec, json);

        if ((true == slot.enabled) && (true == slot.hasValue))
        {
            snprintf(buf, sizeof(buf), "\",\"raw\":%d}", slot.raw);
        }
        else
        {
            snprintf(buf, sizeof(buf), "\",\"raw\":null}");
        }

        json += buf;
    }

    snprintf(buf, sizeof(buf), "],\"scan\":{\"busy\":%s,\"cmd\":%u,\"pos\":%u,\"start\":%u,\"end\":%u,\"rows\":[",
             (TOOL_SCAN == m_toolJob) ? "true" : "false", m_scanCmd, m_scanAddr, m_scanStart, m_scanEnd);
    json += buf;

    first = true;

    for (const auto& entry : m_scanLast)
    {
        uint8_t  cmd  = static_cast<uint8_t>(entry.first >> 16U);
        uint16_t addr = static_cast<uint16_t>(entry.first & 0xFFFFU);
        auto     base = m_scanBaseline.find(entry.first);

        if (false == first)
        {
            json += ",";
        }

        first = false;

        if (m_scanBaseline.end() != base)
        {
            snprintf(buf, sizeof(buf), "[%u,%u,%d,%d]", cmd, addr, entry.second, base->second);
        }
        else
        {
            snprintf(buf, sizeof(buf), "[%u,%u,%d,null]", cmd, addr, entry.second);
        }

        json += buf;
    }

    json += "]}";

    /* RAM search: {"busy","pos","from","to","done","total","ms","hits":[[ram,value,"form"],...]} */
    {
        uint32_t total = (m_searchTo >= m_searchFrom) ? ((m_searchTo - m_searchFrom) / 2U + 1U) : 0U;

        snprintf(buf, sizeof(buf), ",\"srch\":{\"busy\":%s,\"pos\":%u,\"from\":%u,\"to\":%u,",
                 (true == m_searchActive) ? "true" : "false", m_searchPos, m_searchFrom, m_searchTo);
        json += buf;
        {
            /* Seconds left of the pause after the last panel click (0 when not paused). */
            int32_t  pauseLeftMs = static_cast<int32_t>(m_remoteUntilMs - millis());
            bool     paused      = (true == m_searchActive) && (0 < pauseLeftMs);
            unsigned pauseLeftS  = paused ? static_cast<unsigned>((pauseLeftMs + 999) / 1000) : 0U;

            snprintf(buf, sizeof(buf), "\"paused\":%s,\"pleft\":%u,\"follow\":%s,\"fwait\":%s,", paused ? "true" : "false", pauseLeftS,
                     m_searchFollow ? "true" : "false", (m_searchActive && m_searchFollowWait) ? "true" : "false");
            json += buf;
        }
        snprintf(buf, sizeof(buf), "\"done\":%u,\"total\":%u,\"ms\":%u,\"hits\":[",
                 static_cast<unsigned>(m_searchDone), static_cast<unsigned>(total),
                 static_cast<unsigned>((true == m_searchActive) ? (millis() - m_searchStartMs) : 0U));
        json += buf;

        for (size_t i = 0U; i < m_searchHits.size(); ++i)
        {
            snprintf(buf, sizeof(buf), "%s[%u,%u,\"%s\"]", (0U == i) ? "" : ",", m_searchHits[i].ram,
                     m_searchHits[i].value, m_searchHits[i].form);
            json += buf;
        }

        json += "]}";
    }

    /* Sensors: [cmd, addr, raw*10 as value or null] */
    json += ",\"s\":[";

    for (size_t idx = 0U; idx < m_sensorCount; ++idx)
    {
        IVTRego6xxSensor* sensorObj = m_sensors[idx];
        float             value     = sensorObj->state;

        if (0U < idx)
        {
            json += ",";
        }

        if (true == std::isnan(value))
        {
            snprintf(buf, sizeof(buf), "[%u,%u,null]", sensorObj->getCmdId(), sensorObj->getAddr());
        }
        else
        {
            snprintf(buf, sizeof(buf), "[%u,%u,%.1f]", sensorObj->getCmdId(), sensorObj->getAddr(), value);
        }

        json += buf;
    }

    /* Binary sensors: [cmd, addr, 0/1 or null] */
    json += "],\"b\":[";

    bool firstBs = true;

    for (size_t idx = 0U; idx < m_binarySensorCount; ++idx)
    {
        IVTRego6xxBinarySensor* bsObj = m_binarySensors[idx];

        /* Hidden (internal) binary sensors are left off the web page too, for example output P1. */
        if (true == bsObj->is_internal())
        {
            continue;
        }

        if (false == firstBs)
        {
            json += ",";
        }
        firstBs = false;

        if (false == bsObj->has_state())
        {
            snprintf(buf, sizeof(buf), "[%u,%u,null]", bsObj->getCmdId(), bsObj->getAddr());
        }
        else
        {
            snprintf(buf, sizeof(buf), "[%u,%u,%u]", bsObj->getCmdId(), bsObj->getAddr(), (true == bsObj->state) ? 1U : 0U);
        }

        json += buf;
    }

    /* Display rows: [addr, text] */
    json += "],\"t\":[";

    first = true;

    for (const auto& entry : m_textCache)
    {
        if (false == first)
        {
            json += ",";
        }

        first = false;
        snprintf(buf, sizeof(buf), "[%u,\"", entry.first);
        json += buf;
        jsonEscape(entry.second, json);
        json += "\"]";
    }

    /* Numbers: [addr, value or null] */
    json += "],\"n\":[";

#ifdef USE_IVT_REGO6XX_NUMBER
    bool firstNumber = true;

    for (size_t idx = 0U; idx < m_numberCount; ++idx)
    {
        IVTRego6xxNumber* numberObj = m_numbers[idx];
        float             value     = numberObj->state;

        /* The web page knows numbers by address only, so list only system registers (see webRequestSetNumber). */
        if (Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG != numberObj->getReadCmdId())
        {
            continue;
        }

        if (false == firstNumber)
        {
            json += ",";
        }
        firstNumber = false;

        if (true == std::isnan(value))
        {
            snprintf(buf, sizeof(buf), "[%u,null]", numberObj->getAddr());
        }
        else
        {
            snprintf(buf, sizeof(buf), "[%u,%.1f]", numberObj->getAddr(), value);
        }

        json += buf;
    }
#endif

    json += "],\"le\":\"";
    jsonEscape(m_lastErrorCache, json);
    json += "\",\"eh\":\"";
    jsonEscape(m_historyCache, json);
    json += (true == m_commLost) ? "\",\"comm\":false" : "\",\"comm\":true";

    /* Time window for the hot water peak: [on, opens, closes, unix time of the next, running]. Left out if it is
     * not in the YAML. */
    if (true == m_peakKnown)
    {
        snprintf(buf, sizeof(buf), ",\"pk\":[%u,%u,%u,%lu,%u]", (true == m_peakOn) ? 1U : 0U, m_peakFrom, m_peakTo,
                 static_cast<unsigned long>(m_peakNext), (true == m_peakRunning) ? 1U : 0U);
        json += buf;
    }

    json += ",\"msg\":\"";
    jsonEscape(m_webMessage, json);
    json += "\"}";

    return json;
}

void IVTRego6xxCtrl::requestScan(uint8_t cmdId, uint16_t startAddr, uint16_t endAddr)
{
    /* Only read commands are allowed. */
    if ((Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG != cmdId) &&
        (Rego6xxCtrl::CMD_ID_READ_TIMER_REG != cmdId))
    {
        ESP_LOGE(SCAN_TAG, "Scan refused: command 0x%02X is not a read command.", cmdId);
        publishText(m_scanTextSensor, "Fel: endast läskommando 0x02 eller 0x04 tillåts");
        return;
    }

    if (endAddr < startAddr)
    {
        uint16_t tmp = startAddr;
        startAddr    = endAddr;
        endAddr      = tmp;
    }

    if ((endAddr - startAddr) >= MAX_SCAN_COUNT)
    {
        endAddr = startAddr + MAX_SCAN_COUNT - 1U;
        ESP_LOGW(SCAN_TAG, "Scan limited to %u registers (0x%04X-0x%04X).", MAX_SCAN_COUNT, startAddr, endAddr);
    }

    m_scanReqCmd    = cmdId;
    m_scanReqStart  = startAddr;
    m_scanReqEnd    = endAddr;
    m_scanRequested = true;

    publishText(m_scanTextSensor, "Skanning köad...");
}

void IVTRego6xxCtrl::clearScanBaseline()
{
    {
        std::lock_guard<std::mutex> lock(m_dataMutex);
        m_scanBaseline.clear();
    }
    ESP_LOGI(SCAN_TAG, "Scan baseline cleared.");
    publishText(m_scanTextSensor, "Utgångsläge rensat. Nästa skanning blir nytt utgångsläge.");
}

void IVTRego6xxCtrl::requestErrorHistory()
{
    m_historyRequested = true;
    publishText(m_errorHistoryTextSensor, "Läser larmhistorik...");
}


void IVTRego6xxCtrl::publishText(text_sensor::TextSensor* sensor, const std::string& text)
{
    if ((nullptr != sensor) && ((sensor == m_lastErrorTextSensor) || (sensor == m_errorHistoryTextSensor)))
    {
        std::lock_guard<std::mutex> lock(m_dataMutex);

        if (sensor == m_lastErrorTextSensor)
        {
            m_lastErrorCache = text;
        }
        else
        {
            m_historyCache = text;
        }
    }

    if (nullptr != sensor)
    {
        if (MAX_TEXT_LEN < text.size())
        {
            sensor->publish_state(text.substr(0U, MAX_TEXT_LEN - 3U) + "...");
        }
        else
        {
            sensor->publish_state(text);
        }
    }
}

bool IVTRego6xxCtrl::formatError(const Rego6xxErrorRsp* rsp, std::string& text)
{
    uint8_t errorId = rsp->getErrorId();

    if (0xFFU == errorId)
    {
        return false;
    }

    String      rawLog = rsp->getErrorLog();
    std::string log;
    char        buffer[16];

    iso8859_1_to_utf8(rawLog.c_str(), log);

    /* Remove trailing spaces and control characters. */
    while ((false == log.empty()) &&
           ((' ' == log.back()) || ('\0' == log.back()) || (static_cast<unsigned char>(log.back()) < 0x20U)))
    {
        log.pop_back();
    }

    snprintf(buffer, sizeof(buffer), "%u", errorId);
    text = std::string("Kod ") + buffer + ": ";

    if ((sizeof(ERROR_TEXTS_SV) / sizeof(ERROR_TEXTS_SV[0U])) > errorId)
    {
        text += ERROR_TEXTS_SV[errorId];
    }
    else
    {
        text += "okänt larm";
    }

    if (false == log.empty())
    {
        text += " (" + log + ")";
    }

    return true;
}

bool IVTRego6xxCtrl::processTools()
{
    /* Select next job. */
    if (TOOL_NONE == m_toolJob)
    {
        if ((0U < m_verifyLeft) && (0 <= static_cast<int32_t>(millis() - m_verifyNextMs)))
        {
            m_toolJob = TOOL_VERIFY;
        }
        else if (false == m_keyQueue.empty())
        {
            m_toolJob = TOOL_KEY;
        }
        else if (true == m_clockRequested)
        {
            m_clockRequested = false;
            m_clkIo          = CLK_IO_IDLE;
            m_clkPhase       = CLK_P_START;
            m_clkOps.clear();
            m_clkInEdit      = false;
            m_clkDeadline    = millis() + CLK_JOB_TIMEOUT_MS;
            m_toolJob        = TOOL_CLOCK;
            if (CLOCK_CHECK == m_clockMode)
            {
                ESP_LOGD(CLK_TAG, "Kontroll av pumpens klocka startad.");
            }
            else
            {
                ESP_LOGI(CLK_TAG, "Klocksynk startad%s.", (CLOCK_FORCE == m_clockMode) ? " (tvingad)" : "");
            }
        }
        else if (true == m_scanRequested)
        {
            m_scanRequested = false;
            m_scanCmd       = m_scanReqCmd;
            m_scanStart     = m_scanReqStart;
            m_scanEnd       = m_scanReqEnd;
            m_scanAddr      = m_scanStart;
            m_scanRead      = 0U;
            m_scanNew       = 0U;
            m_scanChanges   = 0U;
            m_scanFailed    = 0U;
            m_scanYield     = false;
            m_scanText.clear();
            {
                std::lock_guard<std::mutex> lock(m_dataMutex);
                m_scanLast.clear();
            }
            m_toolJob       = TOOL_SCAN;

            ESP_LOGI(SCAN_TAG, "Skanning startad: kommando 0x%02X, 0x%04X-0x%04X", m_scanCmd, m_scanStart, m_scanEnd);
            publishText(m_scanTextSensor, "Skannar...");
        }
        else if (true == m_historyRequested)
        {
            m_historyRequested = false;
            m_historyCount     = 0U;
            m_historyText.clear();
            m_toolJob          = TOOL_ERROR_HISTORY;
        }
        else if ((false == m_customTimer.isTimerRunning()) || (true == m_customTimer.isTimeout()))
        {
            m_customTimer.start(CUSTOM_READ_PERIOD);
            m_customIndex = 0U;

            while ((MAX_CUSTOM_SLOTS > m_customIndex) && (false == m_customSlots[m_customIndex].enabled))
            {
                ++m_customIndex;
            }

            if (MAX_CUSTOM_SLOTS > m_customIndex)
            {
                m_toolJob = TOOL_CUSTOM;
            }
        }
        else if ((false == m_lastErrorTimer.isTimerRunning()) || (true == m_lastErrorTimer.isTimeout()))
        {
            m_lastErrorTimer.start(LAST_ERROR_READ_PERIOD);

            if (nullptr != m_lastErrorTextSensor)
            {
                m_toolJob = TOOL_LAST_ERROR;
            }
        }
        else if (true == m_searchRequested)
        {
            m_searchRequested = false;
            m_searchActive    = true;
            m_searchPos       = m_searchFrom;
            m_searchDone      = 0U;
            m_searchFailed    = 0U;
            m_searchPrev      = -1;
            m_searchStartMs   = millis();
            {
                std::lock_guard<std::mutex> lock(m_dataMutex);
                m_searchHits.clear();
            }
            ESP_LOGI(SEARCH_TAG, "Sökning startad i RAM 0x%04X-0x%04X efter %u värden.", m_searchFrom, m_searchTo,
                     static_cast<unsigned>(m_searchValues.size()));
            m_toolJob = TOOL_SEARCH;
        }
        else if ((true == m_searchActive) && (0 <= static_cast<int32_t>(millis() - m_remoteUntilMs)))
        {
            /* The search waits while someone uses the panel remote (REMOTE_ACTIVE_MS after the last click).
             * After each search read it skips one round, so display and sensors (handled after the tools)
             * get every other request. Otherwise the search would take every turn. */
            if (true == m_searchYield)
            {
                m_searchYield = false;
            }
            else
            {
                m_toolJob = TOOL_SEARCH;
            }
        }
        else
        {
            ;
        }

        if (TOOL_NONE == m_toolJob)
        {
            return false;
        }
    }

    if (TOOL_CLOCK == m_toolJob)
    {
        return processClock();
    }

    if (TOOL_SEARCH == m_toolJob)
    {
        /* Stopped: end only when no request is in flight. A pending one is finished and released below. */
        if ((false == m_searchActive) && (nullptr == m_toolStdRsp))
        {
            m_toolJob = TOOL_NONE;
            return false;
        }

        if (nullptr == m_toolStdRsp)
        {
            uint16_t index = static_cast<uint16_t>(static_cast<uint16_t>(m_searchPos - SYSREG_RAM_OFFSET) >> 1U);

            if (true == m_searchFollow)
            {
                int32_t left = followSecondsLeft();

                /* Only while the timer runs, otherwise there is nothing to follow. Wait without reading. */
                if (FOLLOW_MIN_S > left)
                {
                    m_searchFollowWait = true;
                    m_searchPrev       = -1;
                    m_searchYield      = true;
                    m_toolJob          = TOOL_NONE;
                    return false;
                }

                m_searchFollowWait = false;
                m_searchFollowSec  = left;
            }

            m_toolStdRsp = m_ctrl.readStd(Rego6xxCtrl::CMD_ID_READ_SYSTEM_REG, index);

            if (nullptr == m_toolStdRsp)
            {
                /* Bus busy, try again next round. */
                m_toolJob = TOOL_NONE;
                return false;
            }
        }
        else if ((true == m_toolStdRsp->isUsed()) && (false == m_toolStdRsp->isPending()))
        {
            if ((true == m_toolStdRsp->isTimeout()) || (false == m_toolStdRsp->isValid()) ||
                (Rego6xxCtrl::DEV_ADDR_HOST != m_toolStdRsp->getDevAddr()))
            {
                ++m_searchFailed;
                m_searchPrev = -1;
            }
            else
            {
                uint16_t word = static_cast<uint16_t>(m_toolStdRsp->getValue() & 0xFFFFU);

                if (true == m_searchFollow)
                {
                    /* Use the timer value from the moment of the request, adjusted for the reply time. */
                    searchMatchFollow(m_searchPos, word, followSecondsLeft());
                }
                else
                {
                    searchMatch(m_searchPos, word);
                }
                m_searchPrev = word;
            }

            ++m_searchDone;
            m_ctrl.release();
            m_toolStdRsp = nullptr;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);

            if (false == m_searchActive)
            {
                /* Stopped while this request was in flight. */
                ;
            }
            else if (m_searchPos >= m_searchTo)
            {
                char buf[96];

                m_searchActive = false;
                snprintf(buf, sizeof(buf), "Sökning klar: %u träffar i %u ord (%u utan svar), %u min.",
                         static_cast<unsigned>(m_searchHits.size()), static_cast<unsigned>(m_searchDone),
                         static_cast<unsigned>(m_searchFailed), static_cast<unsigned>((millis() - m_searchStartMs) / 60000U));
                ESP_LOGI(SEARCH_TAG, "%s", buf);
                setWebMessage(buf);
            }
            else
            {
                m_searchPos = static_cast<uint16_t>(m_searchPos + 2U);
            }

            /* Give the normal polling a turn between every read. */
            m_searchYield = true;
            m_toolJob     = TOOL_NONE;
            return false;
        }

        return true;
    }

    if (TOOL_VERIFY == m_toolJob)
    {
        if (nullptr == m_toolStdRsp)
        {
            m_toolStdRsp = m_ctrl.readStd(Rego6xxCtrl::CMD_ID_READ_TIMER_REG, FAST_RESTART_ADDR);

            if (nullptr == m_toolStdRsp)
            {
                /* Bus busy, try again next round. */
                m_toolJob = TOOL_NONE;
                return false;
            }
        }
        else if ((true == m_toolStdRsp->isUsed()) && (false == m_toolStdRsp->isPending()))
        {
            ++m_verifyNo;

            if ((true == m_toolStdRsp->isTimeout()) || (false == m_toolStdRsp->isValid()) ||
                (Rego6xxCtrl::DEV_ADDR_HOST != m_toolStdRsp->getDevAddr()))
            {
                ESP_LOGW(WRITE_TAG, "Snabbåterstart kontroll %u: inget giltigt svar.", m_verifyNo);
            }
            else
            {
                ESP_LOGI(WRITE_TAG, "Snabbåterstart kontroll %u (%u ms efter skrivning): timer 0x000A = %u",
                         m_verifyNo, static_cast<unsigned>(millis() - m_verifyStartMs),
                         static_cast<unsigned>(m_toolStdRsp->getValue() & 0xFFFFU));

                /* Show the new value at once. Otherwise the sensor keeps the value from before the write for up to
                 * 30 s, and a second press would be computed from it and make the lock longer again. */
                for (size_t sIdx = 0U; sIdx < m_sensorCount; ++sIdx)
                {
                    IVTRego6xxSensor* s = m_sensors[sIdx];

                    if ((Rego6xxCtrl::CMD_ID_READ_TIMER_REG == s->getCmdId()) && (FAST_RESTART_ADDR == s->getAddr()))
                    {
                        m_sensorRaw[sIdx]    = static_cast<int16_t>(m_toolStdRsp->getValue() & 0xFFFFU);
                        m_sensorHasRaw[sIdx] = true;
                        s->publish_state(m_ctrl.toFloat(m_toolStdRsp->getValue()));
                    }
                }

                setWebMessage(((m_toolStdRsp->getValue() & 0xFFFFU) <= m_verifyTarget) ?
                              "Snabbåterstart: klart, spärren är kortad till 20 s." :
                              "Snabbåterstart: pumpen tog inte emot det nya värdet.");
            }

            m_ctrl.release();
            m_toolStdRsp   = nullptr;
            --m_verifyLeft;
            m_verifyNextMs = millis() + VERIFY_PERIOD_MS;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
            m_toolJob      = TOOL_NONE;
            return false;
        }

        return true;
    }

    if (TOOL_KEY == m_toolJob)
    {
        if (true == m_keyQueue.empty())
        {
            m_toolJob = TOOL_NONE;
        }
        else if (nullptr == m_toolConfirmRsp)
        {
            uint16_t qAddr = m_keyQueue.front().first;
            uint8_t  qCmd  = Rego6xxCtrl::CMD_ID_WRITE_FRONT_PANEL;

            if (0U != (qAddr & KEY_CMD07_FLAG))
            {
                qCmd  = Rego6xxCtrl::CMD_ID_WRITE_REG_1B61;
                qAddr = static_cast<uint16_t>(qAddr & ~KEY_CMD07_FLAG);
            }
            else if (0U != (qAddr & KEY_CMD05_FLAG))
            {
                qCmd  = Rego6xxCtrl::CMD_ID_WRITE_TIMER_REG;
                qAddr = static_cast<uint16_t>(qAddr & ~KEY_CMD05_FLAG);
            }

            m_toolConfirmRsp = m_ctrl.writeStd(qCmd, qAddr, m_keyQueue.front().second);

            if (nullptr == m_toolConfirmRsp)
            {
                ESP_LOGW(KEY_TAG, "Knapp 0x%04X kunde inte skickas, bussen upptagen.", m_keyQueue.front().first);
                m_toolJob = TOOL_NONE;
            }
        }
        else if ((true == m_toolConfirmRsp->isUsed()) &&
                 (false == m_toolConfirmRsp->isPending()))
        {
            if ((true == m_toolConfirmRsp->isTimeout()) ||
                (false == m_toolConfirmRsp->isValid()) ||
                (Rego6xxCtrl::DEV_ADDR_HOST != m_toolConfirmRsp->getDevAddr()))
            {
                ESP_LOGW(KEY_TAG, "Knapp 0x%04X: inget giltigt svar.", m_keyQueue.front().first);
            }
            else
            {
                ESP_LOGI(KEY_TAG, "Knapp 0x%04X = 0x%06X skickad.", m_keyQueue.front().first, static_cast<unsigned>(m_keyQueue.front().second));
            }

            m_ctrl.release();
            m_toolConfirmRsp = nullptr;
            m_keyQueue.erase(m_keyQueue.begin());

            if (true == m_keyQueue.empty())
            {
                m_toolJob                 = TOOL_NONE;
                m_displayRefreshRequested = true;
            }

            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            ;
        }

        return (TOOL_NONE != m_toolJob);
    }

    if (TOOL_SCAN == m_toolJob)
    {
        if ((true == m_scanYield) && (nullptr == m_toolStdRsp))
        {
            /* After each scan read, display and sensors (handled after the tools) take one turn.
             * It has to be a round of its own: after every pause the state machine starts over with the buttons
             * and comes to the tools first, so just leaving after a read would let the scan take every turn. */
            m_scanYield = false;
            return false;
        }

        if (nullptr == m_toolStdRsp)
        {
            m_toolStdRsp = m_ctrl.readStd(m_scanCmd, m_scanAddr);

            if (nullptr == m_toolStdRsp)
            {
                ESP_LOGE(SCAN_TAG, "Scan request failed at 0x%04X.", m_scanAddr);
                m_toolJob = TOOL_NONE;
                publishText(m_scanTextSensor, "Fel: kunde inte skicka förfrågan");
            }
        }
        else if ((true == m_toolStdRsp->isUsed()) &&
                 (false == m_toolStdRsp->isPending()))
        {
            if ((true == m_toolStdRsp->isTimeout()) ||
                (false == m_toolStdRsp->isValid()) ||
                (Rego6xxCtrl::DEV_ADDR_HOST != m_toolStdRsp->getDevAddr()))
            {
                ESP_LOGW(SCAN_TAG, "%s0x%04X: inget svar", (Rego6xxCtrl::CMD_ID_READ_TIMER_REG == m_scanCmd) ? "0x04:" : "", m_scanAddr);
                ++m_scanFailed;
            }
            else
            {
                int16_t  raw = static_cast<int16_t>(m_toolStdRsp->getValue() & 0xFFFFU);
                uint32_t key = (static_cast<uint32_t>(m_scanCmd) << 16U) | m_scanAddr;
                std::lock_guard<std::mutex> lock(m_dataMutex);
                auto     it  = m_scanBaseline.find(key);

                m_scanLast[key] = raw;

                ESP_LOGI(SCAN_TAG, "%s0x%04X = %.1f", (Rego6xxCtrl::CMD_ID_READ_TIMER_REG == m_scanCmd) ? "0x04:" : "", m_scanAddr, raw / 10.0F);
                ++m_scanRead;

                if (m_scanBaseline.end() == it)
                {
                    m_scanBaseline[key] = raw;
                    ++m_scanNew;
                }
                else if (it->second != raw)
                {
                    char buffer[48];

                    snprintf(buffer, sizeof(buffer), "%s0x%04X: %.1f>%.1f",
                             (0U == m_scanChanges) ? "" : ", ", m_scanAddr, it->second / 10.0F, raw / 10.0F);
                    m_scanText += buffer;
                    ++m_scanChanges;

                    ESP_LOGI(SCAN_TAG, "Ändrad %s0x%04X: %.1f -> %.1f",
                             (Rego6xxCtrl::CMD_ID_READ_TIMER_REG == m_scanCmd) ? "0x04:" : "",
                             m_scanAddr, it->second / 10.0F, raw / 10.0F);
                }
                else
                {
                    ;
                }
            }

            m_ctrl.release();
            m_toolStdRsp = nullptr;

            if (m_scanAddr >= m_scanEnd)
            {
                char buffer[96];

                if (0U < m_scanChanges)
                {
                    snprintf(buffer, sizeof(buffer), "%u ändringar av %u lästa: ", m_scanChanges, m_scanRead);
                    m_scanText = buffer + m_scanText;
                }
                else if (m_scanNew == m_scanRead)
                {
                    snprintf(buffer, sizeof(buffer), "Utgångsläge sparat: %u register 0x%04X-0x%04X", m_scanRead, m_scanStart, m_scanEnd);
                    m_scanText = buffer;
                }
                else
                {
                    snprintf(buffer, sizeof(buffer), "Inga ändringar (%u register 0x%04X-0x%04X)", m_scanRead, m_scanStart, m_scanEnd);
                    m_scanText = buffer;
                }

                if (0U < m_scanFailed)
                {
                    snprintf(buffer, sizeof(buffer), " [%u utan svar]", m_scanFailed);
                    m_scanText += buffer;
                }

                ESP_LOGI(SCAN_TAG, "Klar: %s", m_scanText.c_str());
                setWebMessage("Skanning klar: " + m_scanText);
                publishText(m_scanTextSensor, m_scanText);
                m_toolJob = TOOL_NONE;
            }
            else
            {
                ++m_scanAddr;
            }

            m_scanYield = true;
            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            ;
        }
    }
    else if (TOOL_CUSTOM == m_toolJob)
    {
        CustomSlot& slot = m_customSlots[m_customIndex];

        if (nullptr == m_toolStdRsp)
        {
            m_customReqCmd  = slot.cmdId;
            m_customReqAddr = slot.addr;
            m_toolStdRsp    = m_ctrl.readStd(m_customReqCmd, m_customReqAddr);

            if (nullptr == m_toolStdRsp)
            {
                m_toolJob = TOOL_NONE;
            }
        }
        else if ((true == m_toolStdRsp->isUsed()) &&
                 (false == m_toolStdRsp->isPending()))
        {
            ReadCheck check = READ_OK;

            if ((false == slot.enabled) || (m_customReqCmd != slot.cmdId) || (m_customReqAddr != slot.addr))
            {
                /* The slot was changed or cleared while the request was in flight: not its value. */
                ;
            }
            else if ((true == m_toolStdRsp->isTimeout()) ||
                     (false == m_toolStdRsp->isValid()) ||
                     (Rego6xxCtrl::DEV_ADDR_HOST != m_toolStdRsp->getDevAddr()))
            {
                ESP_LOGW(SCAN_TAG, "Custom slot %u (0x%02X 0x%04X): no valid response", m_customIndex + 1U, slot.cmdId, slot.addr);

                if (CUSTOM_MAX_FAILS > slot.fails)
                {
                    ++slot.fails;
                }

                if (CUSTOM_MAX_FAILS <= slot.fails)
                {
                    {
                        std::lock_guard<std::mutex> lock(m_dataMutex);
                        slot.hasValue = false;
                    }

                    if (nullptr != slot.sensor)
                    {
                        slot.sensor->publish_state(NAN);
                    }
                }
            }
            else
            {
                int16_t raw = static_cast<int16_t>(m_toolStdRsp->getValue() & 0xFFFFU);

                slot.fails = 0U;
                check      = checkReading(&slot, slot.spec.c_str(), raw, slot.hasValue, slot.raw, CHECK_JUMP_RAW);

                if (READ_OK == check)
                {
                    ESP_LOGD(SCAN_TAG, "Custom slot %u (0x%02X 0x%04X) = %d", m_customIndex + 1U, slot.cmdId, slot.addr, raw);

                    {
                        std::lock_guard<std::mutex> lock(m_dataMutex);
                        slot.raw      = raw;
                        slot.hasValue = true;
                    }

                    if (nullptr != slot.sensor)
                    {
                        slot.sensor->publish_state(raw / 10.0F);
                    }
                }
            }

            m_ctrl.release();
            m_toolStdRsp = nullptr;

            /* Next enabled slot, unless this one is to be read once more. */
            if (READ_AGAIN != check)
            {
                ++m_customIndex;
            }

            while ((MAX_CUSTOM_SLOTS > m_customIndex) && (false == m_customSlots[m_customIndex].enabled))
            {
                ++m_customIndex;
            }

            if (MAX_CUSTOM_SLOTS <= m_customIndex)
            {
                m_toolJob = TOOL_NONE;
            }

            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            ;
        }
    }
    else if ((TOOL_LAST_ERROR == m_toolJob) || (TOOL_ERROR_HISTORY == m_toolJob))
    {
        if (nullptr == m_toolErrorRsp)
        {
            if ((TOOL_LAST_ERROR == m_toolJob) || (0U == m_historyCount))
            {
                m_toolErrorRsp = m_ctrl.readLastError();
            }
            else
            {
                m_toolErrorRsp = m_ctrl.readPrevError();
            }

            if (nullptr == m_toolErrorRsp)
            {
                m_toolJob = TOOL_NONE;
            }
        }
        else if ((true == m_toolErrorRsp->isUsed()) &&
                 (false == m_toolErrorRsp->isPending()))
        {
            bool        isDone = true;
            std::string text;

            if ((true == m_toolErrorRsp->isTimeout()) ||
                (false == m_toolErrorRsp->isValid()) ||
                (Rego6xxCtrl::DEV_ADDR_HOST != m_toolErrorRsp->getDevAddr()))
            {
                ESP_LOGW(ERROR_TAG, "Larmlogg: inget giltigt svar");

                if (TOOL_ERROR_HISTORY == m_toolJob)
                {
                    if (true == m_historyText.empty())
                    {
                        m_historyText = "Kunde inte läsa larmhistorik";
                    }
                }
            }
            else if (TOOL_LAST_ERROR == m_toolJob)
            {
                if (false == formatError(m_toolErrorRsp, text))
                {
                    text = "Inga larm";
                }

                publishText(m_lastErrorTextSensor, text);
            }
            else
            {
                if (true == formatError(m_toolErrorRsp, text))
                {
                    char buffer[8];

                    ESP_LOGI(ERROR_TAG, "Larmhistorik %u: %s", m_historyCount + 1U, text.c_str());
                    snprintf(buffer, sizeof(buffer), "%u) ", m_historyCount + 1U);

                    if (false == m_historyText.empty())
                    {
                        m_historyText += " | ";
                    }

                    m_historyText += buffer + text;
                    ++m_historyCount;

                    if (MAX_ERROR_HISTORY > m_historyCount)
                    {
                        isDone = false;
                    }
                }
                else if (true == m_historyText.empty())
                {
                    m_historyText = "Inga larm i historiken";
                }
                else
                {
                    ;
                }
            }

            m_ctrl.release();
            m_toolErrorRsp = nullptr;

            if (true == isDone)
            {
                if (TOOL_ERROR_HISTORY == m_toolJob)
                {
                    publishText(m_errorHistoryTextSensor, m_historyText);
                }

                m_toolJob = TOOL_NONE;
            }

            m_pauseTimer.start(REGO6xx_REQ_PAUSE);
        }
        else
        {
            ;
        }
    }
    else
    {
        m_toolJob = TOOL_NONE;
    }

    return (TOOL_NONE != m_toolJob);
}

void IVTRego6xxCtrl::noteResponse(bool isOk)
{
    if (true == isOk)
    {
        m_failStreak = 0U;
        m_lastOkMs   = millis();

        if ((nullptr != m_commSensor) && (false == m_commSensor->has_state()))
        {
            m_commSensor->publish_state(true);
        }

        if (true == m_commLost)
        {
            m_commLost = false;
            ESP_LOGW(TAG, "Kontakt med pumpen igen.");

            if (nullptr != m_commSensor)
            {
                m_commSensor->publish_state(true);
            }
        }
    }
    else
    {
        if (UINT8_MAX > m_failStreak)
        {
            ++m_failStreak;
        }

        if ((false == m_commLost) &&
            (COMM_LOST_LIMIT <= m_failStreak) &&
            (COMM_LOST_MS <= (millis() - m_lastOkMs)))
        {
            m_commLost = true;
            ESP_LOGW(TAG, "Ingen kontakt med pumpen på %u s, alla värden sätts till okänt.", static_cast<unsigned>(COMM_LOST_MS / 1000U));
            invalidateAll();

            if (nullptr != m_commSensor)
            {
                m_commSensor->publish_state(false);
            }
        }
    }
}

IVTRego6xxCtrl::ReadCheck IVTRego6xxCtrl::checkReading(const void* key, const char* name, int32_t raw, bool hasLast, int32_t last, int32_t limit)
{
    if (key != m_checkKey)
    {
        /* First reading of this entity in this round. */
        m_checkKey   = nullptr;
        m_checkTries = 0U;
    }

    if ((false == hasLast) || (limit >= std::abs(raw - last)))
    {
        if (nullptr != m_checkKey)
        {
            ESP_LOGW(TAG, "'%s': ett stört svar sorterades bort (rått värde %d, nu %d).", name, static_cast<int>(m_checkRaw), static_cast<int>(raw));
        }

        m_checkKey = nullptr;
        return READ_OK;
    }

    if ((nullptr != m_checkKey) && (limit >= std::abs(raw - m_checkRaw)))
    {
        /* The jump is confirmed by a second reading. */
        m_checkKey = nullptr;
        return READ_OK;
    }

    if (CHECK_MAX_TRIES <= m_checkTries)
    {
        ESP_LOGW(TAG, "'%s': svaren stämmer inte överens, behåller det gamla värdet tills vidare.", name);
        m_checkKey = nullptr;
        return READ_DROP;
    }

    m_checkKey = key;
    m_checkRaw = raw;
    ++m_checkTries;
    return READ_AGAIN;
}

void IVTRego6xxCtrl::invalidateAll()
{
    std::fill(std::begin(m_sensorHasRaw), std::end(m_sensorHasRaw), false);
    std::fill(std::begin(m_numberHasRaw), std::end(m_numberHasRaw), false);
    m_checkKey = nullptr;

    for (size_t idx = 0U; idx < m_sensorCount; ++idx)
    {
        m_sensors[idx]->publish_state(NAN);
    }

    for (size_t idx = 0U; idx < m_binarySensorCount; ++idx)
    {
        m_binarySensors[idx]->invalidate_state();
    }

    for (size_t idx = 0U; idx < m_textSensorCount; ++idx)
    {
        m_textSensors[idx]->publish_state("");
    }

#ifdef USE_IVT_REGO6XX_NUMBER
    for (size_t idx = 0U; idx < m_numberCount; ++idx)
    {
        m_numbers[idx]->publish_state(NAN);
    }
#endif

    for (uint8_t idx = 0U; idx < MAX_CUSTOM_SLOTS; ++idx)
    {
        if (nullptr != m_customSlots[idx].sensor)
        {
            m_customSlots[idx].sensor->publish_state(NAN);
        }
    }

    {
        std::lock_guard<std::mutex> lock(m_dataMutex);

        m_textCache.clear();

        for (uint8_t idx = 0U; idx < MAX_CUSTOM_SLOTS; ++idx)
        {
            m_customSlots[idx].hasValue = false;
        }
    }
}

void IVTRego6xxCtrl::iso8859_1_to_utf8(const char* input, std::string& output)
{
    if (nullptr != input)
    {
        size_t inputLength = strlen(input);
        size_t idx         = 0U;

        for (idx = 0; idx < inputLength; ++idx)
        {
            unsigned char singleChar = static_cast<unsigned char>(input[idx]);

            if (singleChar < 0x80U)
            {
                /* ASCII characters remain the same. */
                output += static_cast<char>(singleChar);
            }
            else if (0xDFU == singleChar)
            {
                /* The panel LCD uses 0xDF for the degree sign (ISO-8859-1 would give 'ß'). */
                output += "\xC2\xB0";
            }
            else if (0xFFU == singleChar)
            {
                /* The panel LCD uses 0xFF for a full block (ISO-8859-1 would give 'ÿ'). */
                output += "\xE2\x96\x88";
            }
            else
            {
                output += static_cast<char>(0xC0U | (singleChar >> 6U));   /* First byte of UTF-8. */
                output += static_cast<char>(0x80U | (singleChar & 0x3FU)); /* Second byte of UTF-8. */
            }
        }
    }
}

/******************************************************************************
 * External Functions
 *****************************************************************************/

/******************************************************************************
 * Local Functions
 *****************************************************************************/

} /* namespace ivt_rego6xx_ctrl */
} /* namespace esphome */
