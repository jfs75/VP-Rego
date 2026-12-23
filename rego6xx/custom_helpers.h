#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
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

/*
 * Hot water peak (VV-spets, the legionella run) in a time window.
 *
 * The pump has no setting for the time of day. Its timer runs out every so many days, and then the peak is done at
 * the next ordinary hot water heating, whenever that is. These functions let the ESP do the run in a window instead,
 * in the last window before the pump's timer runs out, by starting "extra hot water" (the same thing: up to the peak
 * temperature with the electric heater). When the water has reached the peak temperature the pump's timer is set
 * back to the full interval, so the pump does not repeat it. If the ESP is not there, or the run does not reach the
 * temperature, the timer is left alone and the pump does its own peak as usual: the time between two runs never
 * gets longer than what is set in the pump.
 *
 * Only two timers in the pump's RAM are written: extra hot water (0x07:0x0001) and the peak timer (0x07:0x0000).
 */

/** What the plan is based on. Times of day are minutes since midnight, NAN = not read yet. */
struct RegoPeakInput
{
    bool    on       = false; /**< The time window is switched on. */
    bool    ready    = false; /**< The ESP has a valid time and contact with the pump. */
    int64_t minute   = 0;     /**< Running minute (Unix time / 60). */
    int     now      = 0;     /**< Local time. */
    int     from     = 0;     /**< The window opens. */
    int     to       = 0;     /**< The window closes (may be past midnight, same as from = all day). */
    float   left     = 0.0F;  /**< Pump: minutes until the next peak. */
    float   interval = 0.0F;  /**< Pump: minutes between two peaks, 0 = peak switched off. */
    float   temp     = 0.0F;  /**< Pump: hot water temperature. */
    float   stop     = 0.0F;  /**< Pump: peak temperature. */
    float   extra    = 0.0F;  /**< Pump: minutes of extra hot water left. */
    bool    valve    = false; /**< Pump: the diverter valve is in the hot water position. */
};

/**
 * What has been done so far. Forgotten when the ESP restarts. If that happens during a run, the pump ends it by itself
 * when the minutes it was given are up. At worst there is another try in the same window.
 */
struct RegoPeakState
{
    bool    running   = false; /**< A run started from here is in progress. */
    int64_t lastStart = 0;     /**< Running minute of the last start, 0 = none. */
    int64_t lastRearm = 0;     /**< Running minute of the last write to the peak timer, 0 = none. */
    int     rearms    = 0;     /**< Writes to the peak timer since the water was last below the peak temperature. */
    int     fails     = 0;     /**< Runs in a row that did not reach the peak temperature. */
};

/** What to do now. */
struct RegoPeakAction
{
    int  extra = -1;    /**< Write this many minutes of extra hot water, -1 = do not write. */
    bool rearm = false; /**< Set the pump's peak timer to the full interval. */
};

/** The one and only state, shared between the plan and the button. */
inline RegoPeakState& rego_peak_state()
{
    static RegoPeakState state;

    return state;
}

static const int REGO_PEAK_NEED     = 120; /**< Minutes to reserve for a run, so that it ends inside the window. */
static const int REGO_PEAK_MAX      = 180; /**< Longest run in minutes, the same as the pump's own limit (menu 2.7). */
static const int REGO_PEAK_MARGIN   = 240; /**< Do the run now if the timer would run out this soon after the next opening. */
static const int REGO_PEAK_REST     = 720; /**< At most one start in this many minutes. */
static const int REGO_PEAK_TRIES    = 2;   /**< Then leave it to the pump until a run has succeeded. */
static const int REGO_PEAK_LATE     = 2;   /**< Start this many minutes after the opening: the pump is silent on the hour. */
static const int REGO_PEAK_DAY      = 1440;

/** Where in the window the time is. */
struct RegoPeakWindow
{
    bool inside; /**< The window is open. */
    int  pos;    /**< Minutes since it last opened. */
    int  remain; /**< Minutes until it closes (only when open). */
    int  next;   /**< Minutes until it opens the next time. */
    bool room;   /**< Open, with time enough for a run. */
};

inline RegoPeakWindow rego_peak_window(const RegoPeakInput& in)
{
    RegoPeakWindow w;
    int            len = (in.to - in.from + REGO_PEAK_DAY) % REGO_PEAK_DAY;

    if (0 == len)
    {
        len = REGO_PEAK_DAY;
    }

    w.pos    = (in.now - in.from + REGO_PEAK_DAY) % REGO_PEAK_DAY;
    w.inside = (w.pos < len);
    w.remain = len - w.pos;
    w.next   = REGO_PEAK_DAY - w.pos;
    /* A window shorter than a run is used too, but then only right after it has opened. */
    w.room   = w.inside && ((REGO_PEAK_NEED <= w.remain) || (15 > w.pos));

    return w;
}

/** Are the values there that are needed to follow a run, and do they make sense? */
inline bool rego_peak_run_valid(const RegoPeakInput& in)
{
    return in.ready && (false == std::isnan(in.temp)) && (false == std::isnan(in.stop)) &&
           (false == std::isnan(in.extra)) && (45.0F < in.stop);
}

/** Is the pump's peak timer known and in use? Not if the peak is switched off in the pump (interval 0). */
inline bool rego_peak_timer_valid(const RegoPeakInput& in)
{
    return in.ready && (false == std::isnan(in.left)) && (false == std::isnan(in.interval)) &&
           (0.5F < in.interval) && (0.0F <= in.left) && ((in.interval + 1.0F) >= in.left);
}

/**
 * Would the pump's timer run out before the next window, or soon after it opens? It must not run out during a run or
 * right after it: the pump would then start a peak of its own, on top of this one.
 */
inline bool rego_peak_due(const RegoPeakInput& in, const RegoPeakWindow& w)
{
    return in.left < static_cast<float>(w.next + REGO_PEAK_MARGIN);
}

/** Has it been long enough since the last start? One try per window. */
inline bool rego_peak_rested(const RegoPeakInput& in, const RegoPeakState& st)
{
    return (0 == st.lastStart) || (REGO_PEAK_REST <= (in.minute - st.lastStart)) || (in.minute < st.lastStart);
}

/** Note a start, from the plan or from the button. */
inline void rego_peak_started(RegoPeakState& st, int64_t minute)
{
    st.running   = true;
    st.lastStart = minute;
}

/** One step of the plan. Call it about once a minute. */
inline RegoPeakAction rego_peak_step(const RegoPeakInput& in, RegoPeakState& st)
{
    RegoPeakAction act;
    const bool     timer = rego_peak_timer_valid(in);

    if (false == rego_peak_run_valid(in))
    {
        return act;
    }

    /* Past the peak temperature, not just at it: only then does the pump end its own peak, which may have started
     * during the run because the timer ran out. The pump also closes the diverter valve at that point, in case the
     * highest reading was missed. */
    const bool past = (in.temp > (in.stop + 0.04F)) && (95.0F > in.temp);
    const bool done = (true == st.running) && (1.0F <= in.extra) && (false == in.valve) &&
                      (in.temp > (in.stop - 1.0F)) && (10 <= (in.minute - st.lastStart));

    if ((true == past) || (true == done))
    {
        const float full = in.interval - std::min(static_cast<float>(REGO_PEAK_DAY), in.interval / 2.0F);

        st.fails = 0;

        /* The peak temperature is reached, so this counts as a run, however it was started. */
        if ((true == timer) && ((true == in.on) || (true == st.running)) && (in.left < full) && (3 > st.rearms) &&
            ((0 == st.rearms) || (10 <= (in.minute - st.lastRearm))))
        {
            act.rearm    = true;
            st.lastRearm = in.minute;
            ++st.rearms;
        }

        /* Extra hot water would go on holding the temperature with the electric heater until its time is up. */
        if ((true == st.running) && (1.0F <= in.extra))
        {
            act.extra  = 0;
            st.running = false;
        }

        return act;
    }

    st.rearms = 0;

    /* The run from here ended without getting there: the time ran out, or someone switched it off. */
    if ((true == st.running) && (1.0F > in.extra) && (3 < (in.minute - st.lastStart)))
    {
        st.running = false;
        ++st.fails;
    }

    if (false == timer)
    {
        return act;
    }

    /* The pump has done its own peak in the meantime. */
    if (in.left > (in.interval - 60.0F))
    {
        st.fails = 0;
    }

    if ((true == in.on) && (REGO_PEAK_TRIES > st.fails))
    {
        const RegoPeakWindow w = rego_peak_window(in);

        if ((true == w.room) && (REGO_PEAK_LATE <= w.pos) && (true == rego_peak_due(in, w)) &&
            (1.0F > in.extra) && (true == rego_peak_rested(in, st)))
        {
            act.extra = std::min(std::max(w.remain, REGO_PEAK_NEED), REGO_PEAK_MAX);
            rego_peak_started(st, in.minute);
        }
    }

    return act;
}

/** Minutes until the planned run: 0 = now, -1 = not known. Without a window: when the pump's own timer runs out. */
inline int rego_peak_wait(const RegoPeakInput& in, const RegoPeakState& st)
{
    if (false == rego_peak_timer_valid(in))
    {
        return -1;
    }

    if (true == st.running)
    {
        return 0;
    }

    if (false == in.on)
    {
        return static_cast<int>(in.left);
    }

    const RegoPeakWindow w = rego_peak_window(in);

    /* The pump has been left to do it: its timer decides. */
    if (REGO_PEAK_TRIES <= st.fails)
    {
        return static_cast<int>(in.left);
    }

    if ((true == w.room) && (true == rego_peak_due(in, w)) && (true == rego_peak_rested(in, st)))
    {
        return 0;
    }

    /* The first opening at which the timer would no longer last until the opening after that. */
    int wait = (0 == w.pos) ? 0 : w.next;

    while ((in.left - static_cast<float>(wait)) >= static_cast<float>(REGO_PEAK_DAY + REGO_PEAK_MARGIN))
    {
        wait += REGO_PEAK_DAY;
    }

    return wait;
}
