#include "app/live_protocol.hpp"

#include <assert.h>
#include <string.h>

int main()
{
    char line[live_stream::LINE_SIZE];

    storage::SensorSample pressure{};
    pressure.type = storage::SampleType::Pressure;
    pressure.uptime_us = 1234567;
    pressure.acquisition_us = 42;
    pressure.pressure_valid_mask = 0x0f;
    pressure.pressure_raw[0] = 645;
    pressure.pressure_raw[1] = 646;
    pressure.pressure_raw[2] = 647;
    pressure.pressure_raw[3] = 648;
    pressure.pressure_ua[0] = 4000;
    pressure.pressure_ua[1] = 4001;
    pressure.pressure_ua[2] = 4002;
    pressure.pressure_ua[3] = 4003;
    assert(live_stream::format_sample(pressure, line, sizeof(line)) > 0);
    assert(strcmp(line,
                  "P,1234567,42,0F,645,646,647,648,4000,4001,4002,4003\r\n") == 0);

    storage::SensorSample temperature{};
    temperature.type = storage::SampleType::Temperature;
    temperature.uptime_us = 2000000;
    temperature.acquisition_us = 100;
    temperature.cj_valid_mask = 0x0f;
    temperature.tc_valid_mask = 0x05;
    temperature.fault_valid_mask = 0x0f;
    for (unsigned i = 0; i < 4; ++i) {
        temperature.cold_junction_mc[i] = 20000 + static_cast<int32_t>(i);
        temperature.temperature_mc[i] = 30000 + static_cast<int32_t>(i);
        temperature.tc_fault[i] = static_cast<uint8_t>(i);
    }
    assert(live_stream::format_sample(temperature, line, sizeof(line)) > 0);
    assert(strcmp(line,
                  "T,2000000,100,0F,05,0F,20000,30000,00,20001,30001,01,"
                  "20002,30002,02,20003,30003,03\r\n") == 0);

    char short_line[8];
    assert(live_stream::format_sample(pressure, short_line, sizeof(short_line)) == -ENOSPC);
    assert(live_stream::format_sample(pressure, nullptr, 0) == -EINVAL);
    return 0;
}
