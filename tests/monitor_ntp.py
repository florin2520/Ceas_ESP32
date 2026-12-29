"""Probă pasivă T4.09, fără resetare sau programare inițiată de script."""
import argparse
import re
import time

import serial

SYNC = re.compile(
    r"I \((\d+)\) time_sync: Sincronizare NTP reusita "
    r"(\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}), interval (\d+) min"
)
START = re.compile(r"I \((\d+)\) time_sync: SNTP pornit; interval (\d+) min")
IP = re.compile(r"I \((\d+)\) esp_netif_handlers: sta ip: ([0-9.]+)")
DIAG = re.compile(r"I \((\d+)\) ceas: Diagnostic Ceas_ESP32 (v[\w.-]+)")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM9")
    parser.add_argument("--minutes", type=int, default=65)
    args = parser.parse_args()
    if not re.fullmatch(r"COM[1-9][0-9]*", args.port.upper()) or not 1 <= args.minutes <= 65:
        raise SystemExit("Port sau durata invalida.")
    end = time.monotonic() + args.minutes * 60
    port = None
    started = False
    ready_reported = False
    events = []
    try:
        while time.monotonic() < end:
            try:
                if port is None:
                    port = serial.Serial(port=None, baudrate=115200, timeout=0.5)
                    port.port = args.port.upper()
                    port.dtr = port.rts = False
                    port.open()
                    if not ready_reported:
                        print("Monitor pasiv pregatit. Realimenteaza placa o singura data.", flush=True)
                        ready_reported = True
                    else:
                        print("Port reconectat.", flush=True)
                line = port.readline().decode("utf8", errors="replace").strip()
            except (OSError, serial.SerialException):
                if port is not None:
                    port.close()
                port = None
                time.sleep(0.25)
                continue
            start = START.fullmatch(line)
            if start:
                events.clear()
                started = True
                print(f"SNTP pornit la {start[1]} ms, P09={start[2]} min", flush=True)
                if int(start[2]) != 30:
                    print("P09 trebuie sa fie 30 pentru aceasta proba.", flush=True)
                    return 2
            ip = IP.match(line)
            if ip:
                print(f"IPv4: {ip[2]} la {ip[1]} ms", flush=True)
            diag = DIAG.match(line)
            if diag:
                print(f"Diagnostic {diag[2]} la {diag[1]} ms", flush=True)
            sync = SYNC.fullmatch(line)
            if not sync or not started:
                continue
            stamp = int(sync[1])
            if int(sync[3]) != 30:
                print(f"P09 = {sync[3]} min; proba intrerupta.", flush=True)
                return 2
            if events and stamp <= events[-1]:
                events.clear()
            events.append(stamp)
            print(f"Sincronizare {len(events)}: {sync[2]}, uptime {stamp} ms", flush=True)
            if len(events) == 3:
                intervals = [(b - a) / 1000 for a, b in zip(events, events[1:])]
                print("Intervale masurate:", intervals, "s", flush=True)
                if all(abs(seconds - 1800) <= 15 for seconds in intervals):
                    print("T4.09 NTP OK", flush=True)
                    return 0
                print("Interval diferit de 1800 s; analiza necesara.", flush=True)
                return 3
        print(f"Termen expirat. Sincronizari consecutive capturate: {len(events)}", flush=True)
        return 4
    finally:
        if port is not None:
            port.close()


if __name__ == "__main__":
    raise SystemExit(main())
