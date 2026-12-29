"""Inițializare locală, interactivă, numai cu imaginea separată deja instalată."""
import argparse
import getpass
import re
import time
import warnings

import serial

READY = re.compile(rb"CEAS_INIT READY ([0-9a-f]{8}) ([0-9a-f]{2})")
DEVICE_ERROR = re.compile(rb"CEAS_INIT ERROR (ESP_[A-Z0-9_]+|TABLE)")


class ProvisionError(RuntimeError):
    """Mesaje de diagnostic controlate, fără date de intrare."""


def wait_ready(port):
    end = time.monotonic() + 12
    while time.monotonic() < end:
        line = port.readline().strip()
        match = READY.fullmatch(line)
        if match:
            return match[1], int(match[2], 16)
        if line.startswith(b"CEAS_INIT ERROR"):
            raise ProvisionError("Imaginea de initializare a refuzat tabela sau configuratia.")
    raise ProvisionError("Imaginea de initializare nu raspunde. Verifica portul si reporneste placa.")


def ask_pass():
    # Nu acceptăm fallback cu ecou, de exemplu stdin redirecționat.
    while True:
        with warnings.catch_warnings():
            warnings.simplefilter("error", getpass.GetPassWarning)
            first = getpass.getpass("Parola AP (16-63 caractere ASCII, fara ecou): ")
            if not 16 <= len(first) <= 63:
                print("Parola trebuie sa aiba intre 16 si 63 de caractere. Reincearca.")
                continue
            if not all(32 <= ord(c) <= 126 for c in first):
                print("Foloseste caractere ASCII imprimabile, fara diacritice. Reincearca.")
                continue
            second = getpass.getpass("Repeta parola AP: ")
        if first != second:
            print("Cele doua parole nu coincid. Reincearca.")
            continue
        return bytearray(first, "ascii")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM9")
    parser.add_argument("--key", type=int, required=True, choices=range(6))
    args = parser.parse_args()
    if not re.fullmatch(r"COM[1-9][0-9]*", args.port.upper()):
        raise ValueError("Port invalid.")
    print("Daca este gol, cheia va fi programata ireversibil. Foloseste o parola aleatorie individuala.")
    if input(f"Scrie PROGRAMEAZA KEY{args.key} pentru confirmare > ") != f"PROGRAMEAZA KEY{args.key}":
        print("Anulat.")
        return
    secret = ask_pass()
    packet = bytearray()
    try:
        input(f"Realimenteaza placa, asteapta sa reapara {args.port.upper()}, apoi apasa Enter > ")
        with serial.Serial(port=None, baudrate=115200, timeout=1, write_timeout=2) as port:
            port.port = args.port.upper()
            port.dtr = False
            port.rts = False
            port.open()
            nonce, mask = wait_ready(port)
            if not mask & (1 << args.key):
                raise ProvisionError("Blocul ales nu este disponibil in imaginea de initializare.")
            print(f"Blocul KEY{args.key} este disponibil pentru initializare sau reluare.")
            packet.extend(b"CEASINIT1 " + nonce + f" {args.key} ".encode("ascii"))
            packet.extend(secret)
            packet.append(10)
            port.reset_input_buffer()
            port.write(packet)
            port.flush()
            end = time.monotonic() + 30
            while time.monotonic() < end:
                line = port.readline().strip()
                if line == b"CEAS_INIT OK":
                    print("Initializare confirmata. Instaleaza firmware-ul normal.")
                    return
                status = DEVICE_ERROR.fullmatch(line)
                if status:
                    raise ProvisionError(f"Placa a refuzat initializarea ({status[1].decode('ascii')}). Verifica eFuse.")
                if line == b"CEAS_INIT INVALID":
                    raise ProvisionError("Comanda a fost respinsa inainte de programare.")
                if line == b"CEAS_INIT EXPIRED":
                    raise ProvisionError("Sesiunea de initializare a expirat.")
            raise ProvisionError("Rezultat necunoscut. Verifica eFuse inainte de a repeta.")
    finally:
        secret[:] = b"\0" * len(secret)
        packet[:] = b"\0" * len(packet)


if __name__ == "__main__":
    try:
        main()
    except ProvisionError as exc:
        raise SystemExit(f"Operatie oprita: {exc}")
    except (OSError, EOFError, ValueError, RuntimeError, getpass.GetPassWarning, KeyboardInterrupt) as exc:
        # Nu afișăm datele primite de la dispozitiv sau valoarea parolei.
        raise SystemExit(f"Operatie oprita: {type(exc).__name__}. Verifica portul si starea initializarii.")
