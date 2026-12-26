#!/usr/bin/env python3
"""Hardware kernel checks over the USB-TTL console on COM7."""

import sys
import time

import serial

PORT = "COM7"
BAUD = 115200


def fail(message: str, log: str) -> None:
    """Print a failure, dump the captured UART log, and exit.

    @param message Description of the failed check.
    @param log UART text collected so far.
    """
    print(f"FAIL serial: {message}")
    print("==== LOG ====")
    print(log)
    sys.exit(1)


def read_for(port: serial.Serial, seconds: float) -> str:
    """Read UART bytes for a fixed time window.

    @param port Open serial port.
    @param seconds How long to keep reading.
    @return Decoded text, with replacement for invalid bytes.
    """
    deadline = time.time() + seconds
    chunks = []
    while time.time() < deadline:
        data = port.read(256)
        if data:
            chunks.append(data)
    return b"".join(chunks).decode("ascii", errors="replace")


def command(port: serial.Serial, text: str, wait: float) -> str:
    """Send one shell command and collect the reply.

    @param port Open serial port.
    @param text Command without a trailing newline.
    @param wait Seconds to wait for output.
    @return UART text received after the command.
    """
    port.write((text + "\n").encode("ascii"))
    port.flush()
    return read_for(port, wait)


def main() -> int:
    """Run shell, task, and Ctrl+C checks against the board on COM7.

    @return 0 if every check passes.
    """
    log = ""
    port = serial.Serial(PORT, BAUD, timeout=0.2)
    try:
        time.sleep(0.2)
        port.reset_input_buffer()
        port.write(b"\x03")
        port.flush()
        log += read_for(port, 0.4)
        port.write(b"\n")
        port.flush()
        log += read_for(port, 0.3)

        reply = command(port, "help", 0.6)
        log += reply
        if "commands:" not in reply:
            fail("help did not list commands", log)

        reply = command(port, "ps", 0.6)
        log += reply
        if "idle" not in reply or "shell" not in reply:
            fail("ps did not show idle and shell", log)

        reply = command(port, "uptime", 0.5)
        log += reply
        if "ticks " not in reply:
            fail("uptime did not print ticks", log)

        reply = command(port, "high", 0.8)
        log += reply
        if "started high" not in reply:
            fail("high did not start", log)

        more = read_for(port, 0.6)
        log += more
        if "H" not in (reply + more):
            fail("high task did not print H", log)

        reply = command(port, "ps", 0.6)
        log += reply
        if "high" not in reply:
            fail("ps did not show high", log)

        port.write(b"\x03")
        port.flush()
        reply = read_for(port, 0.6)
        log += reply
        if "stopped " not in reply and "^C" not in reply:
            fail("Ctrl+C did not interrupt", log)

        reply = command(port, "ps", 0.6)
        log += reply
        if "high" in reply:
            fail("high still present after Ctrl+C", log)
        if "idle" not in reply or "shell" not in reply:
            fail("idle/shell missing after Ctrl+C", log)
    finally:
        try:
            port.write(b"\x03")
            port.flush()
        except serial.SerialException:
            pass
        port.close()

    print("PASS serial kernel")
    return 0


if __name__ == "__main__":
    sys.exit(main())
