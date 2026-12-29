"""V-34/V-35: eroare DS18B20 și revenire cu bootloaderul real în QEMU."""

from pathlib import Path
import re
import subprocess
import tempfile

from simulate_rollback import BUILD, fixture_nvs, init_flash, link_test, qemu_path, require, run, state


def main(tmp):
    cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
    python = re.search(r"^PYTHON:\w+=(.*)$", cache, re.M)[1]
    key = tmp / "test.pem"
    espsecure = [python, "-B", "-m", "espsecure"]
    subprocess.run([*espsecure, "generate-signing-key", "--version", "2", key], check=True, timeout=30)
    images = []
    for mode in ("success", "sensor_fault"):
        folder = tmp / mode
        folder.mkdir()
        app, compiler = link_test(folder, boot_check=mode, mock=mode == "sensor_fault")
        signed = folder / "signed.bin"
        subprocess.run([*espsecure, "sign-data", "--version", "2", "--keyfile", key,
                        "--output", signed, app], check=True, timeout=30)
        images.append(signed)
    flash = tmp / "flash.bin"
    nvs = fixture_nvs(tmp, python)
    init_flash(flash, images[0], nvs, images[1])
    qemu = qemu_path(compiler)
    log = run(qemu, flash, timeout=70)
    for line in log.splitlines():
        if b"V35" in line or b"DS18B20" in line:
            print(line.decode("ascii", errors="ignore"), flush=True)
    require(log, b"Test DS18B20 indisponibil confirmat", b"revenire la versiunea anterioara")
    assert re.findall(rb"Absenta simulata (\d)/4", log) == [b"1", b"2", b"3", b"4"]
    assert b"DS18B20 401/16 C" in log.split(b"Absenta simulata 4/4")[-1]
    assert state(flash, 0x1b000) == (2, 3)
    require(run(qemu, flash), b"ota_0 @ 0x20000", b"SIM OTA NVS OK")
    print("V-35: eroare, recuperare DS18B20, revenire OTA", flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="ceas_sensor_") as folder:
        main(Path(folder))
