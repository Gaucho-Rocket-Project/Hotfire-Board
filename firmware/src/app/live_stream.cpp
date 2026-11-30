#include "app/live_stream.hpp"
#include "app/live_protocol.hpp"
#include "app/sensor_logging.hpp"
#include "drivers/sd.hpp"

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

#include <errno.h>
#include <stdio.h>
#include <string.h>

LOG_MODULE_REGISTER(live_stream, LOG_LEVEL_INF);

namespace {

constexpr size_t SAMPLE_QUEUE_DEPTH = 32;
constexpr size_t COMMAND_SIZE = 48;

K_MSGQ_DEFINE(sample_queue, sizeof(storage::SensorSample), SAMPLE_QUEUE_DEPTH, 4);
K_THREAD_STACK_DEFINE(stream_stack, 3072);
k_thread stream_thread;

const device* live_uart = nullptr;
atomic_t initialized{};
atomic_t streaming{};
atomic_t pressure_counter{};
atomic_t sent_samples{};
atomic_t dropped_samples{};
atomic_t rx_errors{};

char command[COMMAND_SIZE]{};
size_t command_used = 0;
bool discard_command = false;

void send_text(const char* text)
{
    if (text == nullptr) {
        return;
    }
    while (*text != '\0') {
        uart_poll_out(live_uart, static_cast<unsigned char>(*text++));
    }
}

void send_status()
{
    char response[192];
    const int length = snprintf(
        response,
        sizeof(response),
        "#STATUS,%s,ACQ,%s,P_HZ,%u,T_HZ,%u,QUEUED,%u,SENT,%ld,DROPPED,%ld,RX_ERRORS,%ld\r\n",
        atomic_get(&streaming) ? "RUNNING" : "STOPPED",
        sensor_logging::active() ? "RUNNING" : "STOPPED",
        live_stream::PRESSURE_RATE_HZ,
        live_stream::TEMPERATURE_RATE_HZ,
        static_cast<unsigned>(k_msgq_num_used_get(&sample_queue)),
        static_cast<long>(atomic_get(&sent_samples)),
        static_cast<long>(atomic_get(&dropped_samples)),
        static_cast<long>(atomic_get(&rx_errors))
    );
    if (length > 0 && static_cast<size_t>(length) < sizeof(response)) {
        send_text(response);
    }
}

void handle_command()
{
    command[command_used] = '\0';

    if (strcmp(command, "START") == 0) {
        atomic_clear(&streaming);
        k_msgq_purge(&sample_queue);
        atomic_clear(&pressure_counter);
        atomic_set(&streaming, 1);
        send_text("#OK,START\r\n");
        if (!sensor_logging::active()) {
            send_text("#WARN,ACQUISITION_STOPPED\r\n");
        }
    } else if (strcmp(command, "STOP") == 0) {
        atomic_clear(&streaming);
        k_msgq_purge(&sample_queue);
        send_text("#OK,STOP\r\n");
    } else if (strcmp(command, "STATUS") == 0) {
        send_status();
    } else if (strcmp(command, "PING") == 0) {
        send_text("#PONG\r\n");
    } else if (command[0] != '\0') {
        send_text("#ERR,COMMAND\r\n");
    }
}

void consume_byte(unsigned char byte)
{
    if (byte != '\n') {
        if (discard_command) {
            return;
        }
        if (byte == '\r') {
            return;
        }
        if (byte < 32 || byte > 126 || command_used == sizeof(command) - 1) {
            discard_command = true;
            return;
        }
        command[command_used++] = static_cast<char>(byte);
        return;
    }

    if (discard_command) {
        atomic_inc(&rx_errors);
        send_text("#ERR,COMMAND\r\n");
    } else {
        handle_command();
    }
    command_used = 0;
    discard_command = false;
}

void poll_commands()
{
    for (unsigned i = 0; i < 64; ++i) {
        unsigned char byte = 0;
        const int ret = uart_poll_in(live_uart, &byte);
        if (ret == 0) {
            consume_byte(byte);
            continue;
        }
        if (ret != -1 && ret != -EAGAIN) {
            atomic_inc(&rx_errors);
        }
        break;
    }
}

void stream_entry(void*, void*, void*)
{
    send_text("#READY,LIVE_UART,115200,P_HZ,100,T_HZ,10\r\n");

    while (true) {
        poll_commands();

        storage::SensorSample sample{};
        if (atomic_get(&streaming) &&
            k_msgq_get(&sample_queue, &sample, K_NO_WAIT) == 0) {
            char line[live_stream::LINE_SIZE];
            const int length = live_stream::format_sample(sample, line, sizeof(line));
            if (length > 0) {
                send_text(line);
                atomic_inc(&sent_samples);
            } else {
                atomic_inc(&dropped_samples);
            }
            continue;
        }

        k_msleep(1);
    }
}

} // namespace

namespace live_stream {

int initialize(const device* uart)
{
    if (atomic_get(&initialized)) {
        return -EALREADY;
    }
    if (uart == nullptr || !device_is_ready(uart)) {
        return -ENODEV;
    }

    live_uart = uart;
    atomic_set(&initialized, 1);
    k_thread_create(
        &stream_thread,
        stream_stack,
        K_THREAD_STACK_SIZEOF(stream_stack),
        stream_entry,
        nullptr,
        nullptr,
        nullptr,
        8,
        0,
        K_NO_WAIT
    );
    (void)k_thread_name_set(&stream_thread, "live_uart");
    LOG_INF("USART3 live monitor ready at 115200 baud (send START to stream)");
    return 0;
}

void publish(const storage::SensorSample& sample)
{
    if (!atomic_get(&initialized) || !atomic_get(&streaming)) {
        return;
    }

    if (sample.type == storage::SampleType::Pressure) {
        const atomic_val_t index = atomic_inc(&pressure_counter);
        if ((static_cast<unsigned>(index) % PRESSURE_DECIMATION) != 0U) {
            return;
        }
    }

    if (k_msgq_put(&sample_queue, &sample, K_NO_WAIT) != 0) {
        atomic_inc(&dropped_samples);
    }
}

Stats get_stats()
{
    return {
        atomic_get(&initialized) != 0,
        atomic_get(&streaming) != 0,
        k_msgq_num_used_get(&sample_queue),
        static_cast<uint32_t>(atomic_get(&sent_samples)),
        static_cast<uint32_t>(atomic_get(&dropped_samples)),
        static_cast<uint32_t>(atomic_get(&rx_errors))
    };
}

} // namespace live_stream
