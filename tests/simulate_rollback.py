"""Probează otadata și revenirea reală a bootloaderului ESP32-C3 exclusiv în QEMU."""

from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile

from simulate_frames import ROOT, BUILD, read_json, link_test, ota_record


def qemu_path(compiler):
    qemu = shutil.which("qemu-system-riscv32")
    if not qemu:
        tools = next(p for p in compiler.parents if p.name == "tools")
        qemu = next(tools.glob("qemu-riscv32/*/qemu/bin/qemu-system-riscv32.exe"), None)
    if not qemu:
        raise RuntimeError("QEMU indisponibil")
    return qemu


def run(qemu, flash, timeout=8):
    args = [qemu, "-machine", "esp32c3", "-display", "none", "-monitor", "none", "-nic", "none",
            "-serial", "stdio", "-no-reboot", "-drive", f"file={flash},if=mtd,format=raw"]
    with subprocess.Popen(args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW) as proc:
        try:
            log = proc.communicate(timeout=timeout)[0]
        except subprocess.TimeoutExpired:
            proc.terminate()
            log = proc.communicate(timeout=5)[0]
    return log


def require(log, *markers):
    if not all(m in log for m in markers) or b"assert failed" in log or b"Guru Meditation" in log:
        raise RuntimeError(log.decode("utf-8", errors="replace"))


def init_flash(path, first, nvs, second=None):
    layout = read_json("flasher_args.json")
    with path.open("wb") as stream:
        stream.write(b"\xff" * (4 * 1024 * 1024))
        for address, name in layout["flash_files"].items():
            stream.seek(int(address, 16))
            stream.write((first if name == layout["app"]["file"] else BUILD / name).read_bytes())
        stream.seek(0x9000)
        stream.write(nvs.read_bytes())
        if second:
            stream.seek(0x210000)
            stream.write(second.read_bytes())
            stream.seek(0x1a000)
            stream.write(ota_record(1, 2))  # ota_0 VALID
            stream.seek(0x1b000)
            stream.write(ota_record(2, 0))  # ota_1 NEW


def state(path, offset):
    with path.open("rb") as stream:
        stream.seek(offset)
        seq, _, status, crc = struct.unpack("<I20sII", stream.read(32))
    assert ota_record(seq, status)[28:] == struct.pack("<I", crc)
    return seq, status


def fixture_nvs(tmp, python):
    # Configurație publică fictivă, neimplicită, păstrată peste ambele sloturi.
    values = [0, 20, 8, 5, -5, 0, 15, 2, 50, 30, 1, 0, 7, 25, 2, 0, 0, 0, 0, 0, 0, 0]
    (tmp / "settings.bin").write_bytes(struct.pack("<II22hIHH", 2, 17, *values, 0, 0, 0))
    csv = tmp / "settings.csv"
    csv.write_text("key,type,encoding,value\nclock_settings,namespace,,\nconfig_v2,file,binary,settings.bin\n", encoding="ascii")
    project = read_json("project_description.json")
    generator = Path(project["idf_path"]) / "components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py"
    subprocess.run([python, "-B", generator, "generate", csv.name, "settings_nvs.bin", "0x10000"],
                   cwd=tmp, check=True, timeout=30)
    return tmp / "settings_nvs.bin"


def main(tmp):
    config = (ROOT / "sdkconfig").read_text(encoding="utf-8-sig")
    if not all(x in config for x in ("CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y", "CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT=y")):
        raise RuntimeError("Configurație OTA necesară")
    cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
    python = re.search(r"^PYTHON:\w+=(.*)$", cache, re.M)[1]
    nvs = fixture_nvs(tmp, python)
    key = tmp / "qemu_test_key.pem"
    subprocess.run([python, "-B", "-m", "espsecure", "generate-signing-key", "--version", "2",
                    "--scheme", "rsa3072", key], check=True, timeout=30)
    images = {}
    for mode in ("success", "failure", "interrupted"):
        folder = tmp / mode
        folder.mkdir()
        app, compiler = link_test(folder, boot_check=mode)
        signed = folder / "signed.bin"
        subprocess.run([python, "-B", "-m", "espsecure", "sign-data", "--version", "2",
                        "--keyfile", key, "--output", signed, app], check=True, timeout=30)
        images[mode] = signed
    qemu = qemu_path(compiler)
    baseline = tmp / "baseline.bin"
    init_flash(baseline, images["success"], nvs)
    log = run(qemu, baseline)
    # Bootloaderul v6.0.3 înscrie automat ota_0 ca VALID când otadata este gol.
    require(log, b"Set actual ota_seq=1 in otadata[0]", b"Primul cadru primit", b"SIM OTA NVS OK")
    assert state(baseline, 0x1a000) == (1, 2)
    print("OTA baseline: otadata gol -> ota_0 VALID", flush=True)

    good = tmp / "good.bin"
    init_flash(good, images["success"], nvs, images["success"])
    log = run(qemu, good)
    require(log, b"Autotest OTA pending", b"Autotest OTA confirmat (ota_1)", b"SIM OTA NVS OK")
    assert state(good, 0x1b000) == (2, 2)
    print("OTA prima pornire: ota_1 VALID fara Wi-Fi/NTP", flush=True)

    bad = tmp / "bad.bin"
    init_flash(bad, images["success"], nvs, images["failure"])
    log = run(qemu, bad)
    require(log, b"Autotest OTA pending", b"Autotest OTA esuat", b"revenire la versiunea anterioara")
    assert state(bad, 0x1b000) == (2, 3)
    require(run(qemu, bad), b"ota_0 @ 0x20000", b"SIM OTA NVS OK")
    print("OTA autotest esuat: ota_1 INVALID, revenire la ota_0", flush=True)

    interrupted = tmp / "interrupted.bin"
    init_flash(interrupted, images["success"], nvs, images["interrupted"])
    log = run(qemu, interrupted, timeout=3)
    require(log, b"Autotest OTA pending")
    assert b"Autotest OTA confirmat" not in log and state(interrupted, 0x1b000) == (2, 1)
    require(run(qemu, interrupted), b"ota_0 @ 0x20000", b"SIM OTA NVS OK")
    assert state(interrupted, 0x1b000) == (2, 4)
    print("OTA intrerupere prima pornire: ota_1 ABORTED, revenire la ota_0", flush=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="ceas_rollback_") as folder:
        main(Path(folder))
