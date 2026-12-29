"""Pregătește separat imaginea de atelier după compilarea MCP, fără acces serial."""
import hashlib
from pathlib import Path
import tempfile

from simulate_frames import ROOT, BUILD, read_json, link_test, simulate


def main(separator=False, temperature=False, fault=False, light=False, menu=False):
    temperature = temperature or fault
    separator = separator or temperature or light
    variant = "separator" if separator else "atelier"
    marker = b"PROBA T1.09" if separator else b"ATELIER T1.06"
    success = b"SIM T1.09 OK" if separator else b"SIM ATELIER OK"
    if temperature:
        variant, marker, success = "temperatura", b"PROBA T2.04", b"SIM T2.04 OK"
    if fault:
        variant, marker = "absenta", b"ABSENTA SIMULATA"
    if light:
        variant, marker, success = "lumina", b"PROBA T2.06", b"SIM T2.06 OK"
    options = dict(workshop=not separator, separator=separator, temperature=temperature,
                   fault=fault, light=light)
    if menu:
        variant, marker = "meniu", b"PROBA T3.07"
        options = dict(menu=True)
    project = read_json("project_description.json")
    if (Path(project["project_path"]) != ROOT or project["target"] != "esp32c3"
            or read_json("flasher_args.json")["app"]["offset"] != "0x20000"):
        raise SystemExit("Proiect, țintă sau partiție incompatibilă.")
    base = BUILD / project["app_bin"]
    inputs = [p for d in ("main", "components") for p in (ROOT / d).rglob("*") if p.is_file()]
    inputs += [ROOT / f for f in ("CMakeLists.txt", "sdkconfig", "partitions.csv", "sdkconfig.defaults")]
    if any(p.stat().st_mtime_ns > base.stat().st_mtime_ns for p in inputs):
        raise SystemExit("Recompilează proiectul prin MCP înainte de pregătirea atelierului.")

    with tempfile.TemporaryDirectory(prefix="ceas_atelier_") as folder:
        tmp = Path(folder)
        if menu:
            # Suita completă verifică logica meniului și NVS.
            simulate(tmp, *link_test(tmp))
            app, compiler = link_test(tmp, mock=True, **options)
            log = simulate(tmp, app, compiler, workshop=True, timeout=8)
            if marker not in log or b"NVS revizie 0" not in log or b"Diagnostic Ceas_ESP32" not in log or b"panic" in log or b"assert failed" in log:
                raise RuntimeError(log[-2500:].decode("utf8", errors="replace"))
            success = b"SIM T3.07 START OK"
        else:
            log = simulate(tmp, *link_test(tmp, mock=True, **options), workshop=True,
                           timeout=36 if light else 60 if temperature else 16 if separator else 8)
        if not menu and (log.count(success) != 1 or (not separator and log.count(b"ATELIER finalizat") != 1)
                or (fault and (log.count(marker) != 4 or log.count(b"Reluare comunicare") != 1))
                or b"assert failed" in log or b"panic" in log or b"abort()" in log):
            context = log.split(b"assert failed", 1)
            detail = context[0][-950:] + (b"assert failed" + context[1][:450] if len(context) > 1 else b"")
            raise RuntimeError(detail.decode("utf8", errors="replace"))
        app, _ = link_test(tmp, **options)
        image = app.read_bytes()
        if (len(image) > 0x1f0000 or marker not in image
                or (not fault and b"ABSENTA SIMULATA" in image)
                or success in image or marker in base.read_bytes()):
            raise RuntimeError("Verificarea imaginilor a eșuat.")
        output = ROOT / "build-workshop"
        output.mkdir(exist_ok=True)
        name = f"Ceas_ESP32-{project['project_version']}-{variant}.bin"
        (output / name).write_bytes(image)
        (output / name).with_suffix(".elf").write_bytes(app.with_suffix(".elf").read_bytes())
        print(success.decode(), name, len(image), hashlib.sha256(image).hexdigest())


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--separator", action="store_true", help="Proba T1.09 pe GPIO5")
    modes.add_argument("--temperature", action="store_true", help="Proba T2.04 cu DS18B20")
    modes.add_argument("--fault", action="store_true", help="T2.04 cu patru erori simulate")
    modes.add_argument("--light", action="store_true", help="T2.06 cu fotorezistorul R22")
    modes.add_argument("--menu", action="store_true", help="T3.07 cu ora simulata si NVS")
    main(**vars(parser.parse_args()))
