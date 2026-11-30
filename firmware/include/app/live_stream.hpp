#ifndef APP_LIVE_STREAM_HPP
#define APP_LIVE_STREAM_HPP

#include <stddef.h>
#include <stdint.h>

struct device;

namespace storage {
struct SensorSample;
}

namespace live_stream {

struct Stats {
    bool initialized = false;
    bool streaming = false;
    size_t pending = 0;
    uint32_t sent = 0;
    uint32_t dropped = 0;
    uint32_t rx_errors = 0;
};

// Initialize the 115200-baud J4/USART3 monitor link. Streaming begins only
// after the computer sends "START\n".
int initialize(const device* uart);

// Nonblocking. Pressure is decimated from 1000 Hz to 100 Hz; every 10 Hz
// temperature frame is offered. A full queue drops the new live copy only.
void publish(const storage::SensorSample& sample);

Stats get_stats();

} // namespace live_stream

#endif // APP_LIVE_STREAM_HPP
