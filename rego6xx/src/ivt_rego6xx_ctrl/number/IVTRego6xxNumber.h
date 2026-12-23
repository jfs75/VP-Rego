/* MIT License
 *
 * Copyright (c) 2025 - 2026 Andreas Merkle <web@blue-andi.de>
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
 * @brief  IVT rego6xx controller number.
 * @author Andreas Merkle <web@blue-andi.de>
 *
 * @addtogroup APP_LAYER
 *
 * @{
 */

#pragma once

/******************************************************************************
 * Compile Switches
 *****************************************************************************/

/******************************************************************************
 * Includes
 *****************************************************************************/
#include <Arduino.h>
#include "esphome/components/number/number.h"
#include <cmath>

/******************************************************************************
 * Macros
 *****************************************************************************/

/******************************************************************************
 * Types and Classes
 *****************************************************************************/

/** ESPHome namspace */
namespace esphome
{

/** IVT rego6xx controller namespace */
namespace ivt_rego6xx_ctrl
{

/**
 * IVT Rego6xx number for ESPHome.
 */
/* Only number::Number as base: it already holds the traits. Also inheriting number::NumberTraits
 * makes set_range() ambiguous in newer ESPHome versions. */
class IVTRego6xxNumber : public number::Number
{
public:

    /**
     * Constructs the IVT rego6xx number.
     *
     * @param[in] readCmdId     Command id to send to the heatpump to read value.
     * @param[in] writeCmdId    Command id to send to the heatpump to write value.
     * @param[in] addr          Address to read by the command.
     */
    IVTRego6xxNumber(uint8_t readCmdId, uint8_t writeCmdId, uint16_t addr) :
        m_readCmdId(readCmdId),
        m_writeCmdId(writeCmdId),
        m_addr(addr),
        m_value(0.0F),
        m_isUpdateRequested(false)
    {
        /* ESPHome starts a number at 0.0. Unknown until the first read, or 0.0 would be taken for a real value. */
        state = NAN;
    }

    /**
     * Destroys the IVT rego6xx number.
     */
    ~IVTRego6xxNumber()
    {
    }

    /**
     * Get the command id to send to the heatpump to read a value.
     *
     * @return The command id to send to the heatpump.
     */
    uint8_t getReadCmdId() const
    {
        return m_readCmdId;
    }

    /**
     * Get the command id to send to the heatpump to write a value.
     *
     * @return The command id to send to the heatpump.
     */
    uint8_t getWriteCmdId() const
    {
        return m_writeCmdId;
    }

    /**
     * Get the address to read by the command.
     *
     * @return The address to read by the command.
     */
    uint16_t getAddr() const
    {
        return m_addr;
    }

    /** Address used when writing (normally the same as the read address). */
    uint16_t getWriteAddr() const
    {
        return m_hasWriteAddr ? m_writeAddr : m_addr;
    }

    /** Write to another address than the one that is read (e.g. 0x201D written, 0x001D read). */
    void setWriteAddr(uint16_t writeAddr)
    {
        m_writeAddr    = writeAddr;
        m_hasWriteAddr = true;
    }

    /**
     * Is number update requested?
     *
     * @return If number update is requested, it will return true otherwise false.
     */
    bool isUpdateRequested() const
    {
        return m_isUpdateRequested;
    }

    /**
     * Get the value to write by the command.
     *
     * @return The value to write by the command.
     */
    float getValue()
    {
        m_isUpdateRequested = false;

        return m_value;
    }

    /** Request (again) that the value is written to the heat pump. */
    void requestWrite(float value)
    {
        m_value             = value;
        m_isUpdateRequested = true;
    }

    /** Set the scale factor: raw register value = value * factor. */
    void setFactor(float factor)
    {
        if (0.0F < factor)
        {
            m_factor = factor;
        }
    }

    /** Convert a shown value to the raw 16-bit register value (two's complement). */
    uint32_t toRaw(float value) const
    {
        long raw = lroundf(value * m_factor);

        return static_cast<uint32_t>(raw) & 0xFFFFU;
    }

    /** Read the raw register as unsigned (0..65535) instead of signed. */
    void setUnsigned(bool isUnsigned)
    {
        m_isUnsigned = isUnsigned;
    }

    /** Convert a raw 16-bit register value to the shown value. */
    float fromRaw(uint32_t raw) const
    {
        if (true == m_isUnsigned)
        {
            return static_cast<float>(raw & 0xFFFFU) / m_factor;
        }

        return static_cast<int16_t>(raw & 0xFFFFU) / m_factor;
    }

private:

    uint8_t  m_readCmdId;         /**< Command id to send to the heatpump to read value. */
    uint8_t  m_writeCmdId;        /**< Command id to send to the heatpump to write value. */
    uint16_t m_addr;              /**< Address to read by the command. */
    float    m_value;             /**< Value to write by the command. */
    bool     m_isUpdateRequested; /**< Flag to indicate whether a number update is requested. */
    float    m_factor = 10.0F;    /**< Raw register value = value * factor. */
    bool     m_isUnsigned = false; /**< Raw register is unsigned. */
    uint16_t m_writeAddr = 0U;     /**< Write address, if different from m_addr. */
    bool     m_hasWriteAddr = false; /**< m_writeAddr is set. */

    /** No default constructor. */
    IVTRego6xxNumber();
    /** No copy constructor. */
    IVTRego6xxNumber(const IVTRego6xxNumber& other)            = delete;
    /** No assignment operator. */
    IVTRego6xxNumber& operator=(const IVTRego6xxNumber& other) = delete;
    /** No move constructor. */
    IVTRego6xxNumber(IVTRego6xxNumber&& other)                 = delete;

    /**
     * Set the value of the number.
     *
     * @param[in] value The value as validated by the NumberCall.
     */
    void control(float value) override
    {
        m_value             = value;
        m_isUpdateRequested = true;
    }
};

} /* namespace ivt_rego6xx_ctrl */
} /* namespace esphome */

/******************************************************************************
 * Functions
 *****************************************************************************/

/** @} */