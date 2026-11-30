#!/usr/bin/env python3
"""Receive the DAQ's first-stage USART3 live monitor stream."""

import argparse
import pathlib
import sys

import serial


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Read live pressure/temperature CSV records from DAQ USART3"
    )
    parser.add_argument("port", help="Serial port, for example COM5 or /dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--output", type=pathlib.Path, help="Optional raw line capture")
    parser.add_argument(
        "--no-start",
        action="store_true",
        help="Connect without sending the START command",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    output = args.output.open("a", encoding="ascii", newline="") if args.output else None

    try:
        with serial.Serial(args.port, args.baud, timeout=1) as link:
            if not args.no_start:
                link.write(b"START\n")

            print(f"Listening on {args.port} at {args.baud} baud; Ctrl+C stops")
            while True:
                raw = link.readline()
                if not raw:
                    continue
                text = raw.decode("ascii", errors="replace")
                sys.stdout.write(text)
                sys.stdout.flush()
                if output:
                    output.write(text)
                    output.flush()
    except KeyboardInterrupt:
        try:
            if "link" in locals() and link.is_open:
                link.write(b"STOP\n")
        except serial.SerialException:
            pass
        return 0
    except serial.SerialException as error:
        print(f"Serial error: {error}", file=sys.stderr)
        return 1
    finally:
        if output:
            output.close()


if __name__ == "__main__":
    raise SystemExit(main())
