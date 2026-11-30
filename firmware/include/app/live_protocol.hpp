#ifndef APP_LIVE_PROTOCOL_HPP
#define APP_LIVE_PROTOCOL_HPP

#include "drivers/sd.hpp"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>

namespace live_stream {

inline constexpr unsigned PRESSURE_RATE_HZ = 100;
inline constexpr unsigned TEMPERATURE_RATE_HZ = 10;
inline constexpr unsigned PRESSURE_DECIMATION = 10;
inline constexpr size_t LINE_SIZE = 256;

// Monitor protocol, version 1. Invalid channel values are zero; masks say
// which values are usable. UTC is already retained in the SD log, while the
// compact live link uses acquisition uptime for ordering.
inline int format_sample(const storage::SensorSample& sample,
                         char* output, size_t capacity)
{
    if (output == nullptr || capacity == 0) {
        return -EINVAL;
    }

    int length = 0;
    if (sample.type == storage::SampleType::Pressure) {
        length = snprintf(
            output,
            capacity,
            "P,%llu,%u,%02X,%u,%u,%u,%u,%ld,%ld,%ld,%ld\r\n",
            static_cast<unsigned long long>(sample.uptime_us),
            static_cast<unsigned>(sample.acquisition_us),
            static_cast<unsigned>(sample.pressure_valid_mask),
            static_cast<unsigned>(sample.pressure_raw[0]),
            static_cast<unsigned>(sample.pressure_raw[1]),
            static_cast<unsigned>(sample.pressure_raw[2]),
            static_cast<unsigned>(sample.pressure_raw[3]),
            static_cast<long>(sample.pressure_ua[0]),
            static_cast<long>(sample.pressure_ua[1]),
            static_cast<long>(sample.pressure_ua[2]),
            static_cast<long>(sample.pressure_ua[3])
        );
    } else {
        length = snprintf(
            output,
            capacity,
            "T,%llu,%u,%02X,%02X,%02X,"
            "%ld,%ld,%02X,%ld,%ld,%02X,"
            "%ld,%ld,%02X,%ld,%ld,%02X\r\n",
            static_cast<unsigned long long>(sample.uptime_us),
            static_cast<unsigned>(sample.acquisition_us),
            static_cast<unsigned>(sample.cj_valid_mask),
            static_cast<unsigned>(sample.tc_valid_mask),
            static_cast<unsigned>(sample.fault_valid_mask),
            static_cast<long>(sample.cold_junction_mc[0]),
            static_cast<long>(sample.temperature_mc[0]),
            static_cast<unsigned>(sample.tc_fault[0]),
            static_cast<long>(sample.cold_junction_mc[1]),
            static_cast<long>(sample.temperature_mc[1]),
            static_cast<unsigned>(sample.tc_fault[1]),
            static_cast<long>(sample.cold_junction_mc[2]),
            static_cast<long>(sample.temperature_mc[2]),
            static_cast<unsigned>(sample.tc_fault[2]),
            static_cast<long>(sample.cold_junction_mc[3]),
            static_cast<long>(sample.temperature_mc[3]),
            static_cast<unsigned>(sample.tc_fault[3])
        );
    }

    if (length < 0) {
        return -EIO;
    }
    if (static_cast<size_t>(length) >= capacity) {
        return -ENOSPC;
    }
    return length;
}

} // namespace live_stream

#endif // APP_LIVE_PROTOCOL_HPP
