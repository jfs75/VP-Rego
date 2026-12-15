#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>

/**
 * Normalize a register specification for the custom register slots.
 * Accepts "0x002F", "47", "0x04:0x0010". Only read commands 0x02 and 0x04.
 *
 * @param[in]  in   Text entered by the user.
 * @param[out] out  Normalized text, "0x002F" or "0x04:0x0010".
 *
 * @return true if valid.
 */
inline bool rego_normalize_reg(const std::string& in, std::string& out)
{
    std::string text;

    for (char c : in)
    {
        if (' ' != c)
        {
            text += c;
        }
    }

    if (true == text.empty())
    {
        return false;
    }

    unsigned long cmd     = 0x02UL;
    std::string   addrStr = text;
    size_t        sep     = text.find(':');

    if (std::string::npos != sep)
    {
        cmd     = strtoul(text.substr(0U, sep).c_str(), nullptr, 0);
        addrStr = text.substr(sep + 1U);
    }

    char*         end  = nullptr;
    unsigned long addr = strtoul(addrStr.c_str(), &end, 0);

    if ((true == addrStr.empty()) || (nullptr == end) || ('\0' != *end) || (0xFFFFUL < addr))
    {
        return false;
    }

    if ((0x02UL != cmd) && (0x04UL != cmd))
    {
        return false;
    }

    char buffer[16];

    if (0x04UL == cmd)
    {
        snprintf(buffer, sizeof(buffer), "0x04:0x%04lX", addr);
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "0x%04lX", addr);
    }

    out = buffer;

    return true;
}
