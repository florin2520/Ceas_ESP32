"""Construiește imaginea separată pentru inițializarea Wi-Fi; lucrăm exclusiv pe PC."""
import hashlib
from pathlib import Path
import tempfile

from flash_image import images, validate
from simulate_frames import ROOT, BUILD, read_json, link_test, simulate

import re


def main():
    choices = images()
    normal = choices[0][1]
    project = read_json("project_description.json")
    with tempfile.TemporaryDirectory(prefix="ceas_provision_") as folder:
        tmp = Path(folder)
        app, compiler = link_test(tmp, provision=True)
        log = simulate(tmp, app, compiler, workshop=True, timeout=8)
        if (not re.search(rb"CEAS_INIT READY [0-9a-f]{8} 20", log)
                or b"CEAS_INIT OK" in log or b"CEAS_INIT ERROR" in log
                or b"panic" in log or b"assert failed" in log):
            raise RuntimeError("Proba QEMU de pornire fara comanda nu a trecut.")
        data = app.read_bytes()
        if b"CEAS_INIT READY" not in data or b"CEAS_INIT READY" in normal.read_bytes():
            raise RuntimeError("Imaginile normala si de initializare nu sunt separate corect.")
        cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
        py = re.search(r"^PYTHON:\w+=(.+)$", cache, re.M)[1]
        tool = [py, "-B", "-m", "esptool", "--chip", "esp32c3"]
        validate(tool, app)
        output = ROOT / "build-workshop"
        output.mkdir(exist_ok=True)
        name = f"Ceas_ESP32-{project['project_version']}-wifi-init.bin"
        (output / name).write_bytes(data)
        (output / name).with_suffix(".elf").write_bytes(app.with_suffix(".elf").read_bytes())
        print("SIM INIT READY OK", name, len(data), hashlib.sha256(data).hexdigest())


if __name__ == "__main__":
    main()
