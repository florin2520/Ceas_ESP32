"""Alege explicit aplicația pentru ota_0 pe o placă Ceas_ESP32 deja inițializată."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"
OFFSET = "0x20000"


def read_config(name):
    return json.loads((BUILD / name).read_text(encoding="utf-8-sig"))


def images():
    project = read_config("project_description.json")
    flash = read_config("flasher_args.json")
    version = project["project_version"]
    normal = BUILD / "Ceas_ESP32.bin"
    config = (ROOT / "sdkconfig").read_text(encoding="utf-8-sig")
    flash_size = flash["flash_settings"]["flash_size"]
    signed_layout = (flash_size == "keep" and "CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT=y" in config
                     and 'CONFIG_ESPTOOLPY_FLASHSIZE="4MB"' in config
                     and normal.read_bytes()[3] >> 4 == 2)
    if (Path(project["project_path"]) != ROOT or project["target"] != "esp32c3"
            or project["project_name"] != "Ceas_ESP32"
            or (flash_size != "4MB" and not signed_layout)
            or flash["app"]["offset"] != OFFSET or flash["app"]["file"] != "Ceas_ESP32.bin"
            or not re.fullmatch(r"v[\w.-]+", version)):
        raise ValueError("Verifica proiectul, tinta si partitiile. Recompileaza.")
    sources = [ROOT / f for f in ("CMakeLists.txt", "sdkconfig", "sdkconfig.defaults", "partitions.csv")]
    sources += [p for d in ("main", "components") for p in (ROOT / d).rglob("*") if p.is_file()]
    if any(p.stat().st_mtime_ns > normal.stat().st_mtime_ns for p in sources):
        raise ValueError("Surse sau configuratie mai noi decat aplicatia. Recompileaza.")
    choices = [("Normal - animatie pana la sincronizare", normal)]
    for name, label in (("meniu", "T3.07 - butoane, meniu si NVS"),
                        ("temperatura", "T2.04 - temperatura reala"),
                        ("lumina", "T2.06 - luminozitate automata"),
                        ("absenta", "T2.04 - absenta simulata, apoi temperatura reala"),
                        ("separator", "T1.09 - separator"), ("atelier", "T1.06 - segmente")):
        path = ROOT / "build-workshop" / f"Ceas_ESP32-{version}-{name}.bin"
        if path.is_file() and path.stat().st_mtime_ns >= normal.stat().st_mtime_ns:
            choices.append((label, path))
    return choices


def validate(tool, path):
    data = path.read_bytes()
    if (not 256 < len(data) <= 0x1f0000 or data[0] != 0xe9 or data[12:14] != b"\x05\x00"
            or data[23] != 1 or hashlib.sha256(data[:-32]).digest() != data[-32:]
            or data[80:112].split(b"\0")[0] != b"Ceas_ESP32"):
        raise ValueError(f"Imagine incompatibila sau corupta: {path.name}")
    subprocess.run([*tool, "image-info", str(path)], check=True, stdout=subprocess.DEVNULL)
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true", help="Verifica imaginile fara acces serial")
    args = parser.parse_args()
    # Instalarea OTA inițială necesită bootloaderul cu rollback și imagine semnată.
    signing_required = "CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT=y" in (ROOT / "sdkconfig").read_text(encoding="utf-8-sig")
    if signing_required and not args.check:
        raise ValueError("Configuratie OTA cu semnatura obligatorie. Foloseste procedura de instalare semnata si verifica slotul activ.")
    if signing_required:
        print("Verificare artefact nesemnat; semnarea si instalarea se fac separat.")
    cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
    python = re.search(r"^PYTHON:\w+=(.+)$", cache, re.M)
    if not python or not Path(python[1]).is_file():
        raise ValueError("Mediul Python ESP-IDF lipseste. Recompileaza proiectul.")
    tool = [python[1], "-B", "-m", "esptool", "--chip", "esp32c3"]
    choices = images()
    for i, (label, path) in enumerate(choices, 1):
        print(f"{i}. {label}  [{path.name}]")
        if args.check:
            print(validate(tool, path))
    if args.check:
        return
    print("Doar aplicatia ota_0, pe placa deja initializata. Inchide monitorul cu Ctrl+].")
    number = input("Numarul imaginii (Enter = anulare) > ").strip()
    if number not in {str(i) for i in range(1, len(choices) + 1)}:
        return
    label, path = choices[int(number) - 1]
    digest = validate(tool, path)
    if path.parent != BUILD:
        print("Pastreaza J3 liber pentru probele de atelier.")
    port = input("Portul placii [COM9] > ").strip().upper() or "COM9"
    if not re.fullmatch(r"COM[1-9][0-9]*", port):
        raise ValueError("Port invalid.")
    print(f"{label}\n{path.name} -> {port} la {OFFSET}\nSHA-256 {digest}")
    if input("Scrie DA pentru programare > ").strip().upper() != "DA":
        return
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError("Imaginea s-a schimbat. Reia selectia.")
    subprocess.run([*tool, "--port", port, "--baud", "460800", "--after", "hard-reset",
                    "write-flash", OFFSET, str(path)], check=True)


if __name__ == "__main__":
    try:
        main()
    except (EOFError, KeyboardInterrupt):
        raise SystemExit("Anulat.")
    except (OSError, KeyError, ValueError, subprocess.CalledProcessError) as exc:
        raise SystemExit(f"Operatie oprita: {exc}")
