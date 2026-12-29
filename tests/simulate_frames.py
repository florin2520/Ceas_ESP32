"""Rulează probele T1.01 și T1.02 în QEMU pe Windows după compilarea ESP-IDF 6.0.3."""

import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import binascii
import struct


ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / "build"


def read_json(name):
    return json.loads((BUILD / name).read_text(encoding="utf-8-sig"))


def link_test(tmp, workshop=False, mock=False, separator=False, temperature=False, fault=False, light=False, menu=False, provision=False, boot_check=None):
    # Refolosim opțiunile și bibliotecile compilării MCP. Toate ieșirile merg în tmp.
    units = {Path(u["file"]): u for u in read_json("compile_commands.json")}
    unit = units[ROOT / ("components/connectivity/credentials.c" if provision else "main/clock_tasks.c")]
    command = unit["command"].split(" -o ")[0]
    compiler = Path(command.split(" -")[0].strip('"'))
    linker = compiler.with_name("riscv32-esp-elf-g++.exe")
    board = ROOT / "components/board"
    board_command = units[board / "board.c"]["command"]
    gpio_include = next(p for p in board_command.split() if "esp_driver_gpio/include" in p)
    nvs_include = next(p for p in units[ROOT / "components/settings/store.c"]["command"].split() if "nvs_flash/include" in p)
    objects = []
    sources = ["workshop"] if workshop else ["test_frame_queue", "test_display_bus", "test_temperature",
                                            "test_light", "test_pages", "test_buttons", "test_menu", "test_wifi_credentials", "test_network_config", "test_time_sync", "test_alarm", "test_status", "test_hardware_tests", "test_ota", "test_ota_transfer"]
    if separator:
        sources = ["separator"]
        if light:
            sources.append("light_demo")
            command += " -DLIGHT_DEMO"
        if temperature:
            sources.append("temperature_demo")
            command += " -DTEMPERATURE_DEMO"
            if fault:
                sources.append("temperature_fault")
                command += " -DTEMPERATURE_FAULT"
        if mock:
            sources.append("test_separator")
            command += " -DSEPARATOR_TEST"
    if mock and not separator and not menu:
        sources.append("test_workshop")
        command += " -DWORKSHOP_TEST"
    if menu:
        sources = ["menu_demo"]
        if mock:
            sources.append("test_menu_demo")
    if provision:
        sources = ["wifi_provision"]
        main_include = ROOT / "main"
        command += f' -I"{main_include}"'
    if boot_check in ("physical_interrupted", "temperature_format", "sensor_fault", "display_fault", "resources"):
        variants = {
            "physical_interrupted": ("rollback_interrupted", "T7.06-pending-30s"),
            "temperature_format": ("temperature_format", "V18-V20-temperature"),
            "sensor_fault": ("sensor_fault", "V34-V35-sensor"),
            "display_fault": ("display_fault", "V34-HT16K33"),
            "resources": ("resources", "T8.02-rc.6"),
        }
        source, version = variants[boot_check]
        sources = [source]
        if boot_check == "resources":
            if mock:
                sources.append("boot_fixture")
                command += f' -I"{ROOT / "main"}" -DRESOURCE_QEMU'
        if boot_check == "display_fault":
            i2c_include = next(p for p in board_command.split() if "esp_driver_i2c/include" in p)
            command += f' -I"{ROOT / "main"}" {i2c_include}'
            if mock:
                sources.append("boot_fixture")
                command += " -DDISPLAY_FAULT_QEMU"
        if boot_check == "sensor_fault" and mock:
            sources.append("boot_fixture")
            command += f' -I"{ROOT / "main"}" -DSENSOR_FAULT_QEMU'
        if boot_check == "temperature_format" and mock:
            command += " -DTEMPERATURE_FORMAT_QEMU"
        # Descriptor distinct doar pentru proba fizică, fără a schimba imaginea normală.
        descriptor = next(unit for path, unit in units.items() if path.name == "esp_app_desc.c")
        flags = descriptor["command"].split(" -o ")[0]
        flags = re.sub(r'-DPROJECT_VER=\S+', lambda _: f'-DPROJECT_VER=\\"{version}\\"', flags)
        obj = tmp / "test_app_desc.o"
        subprocess.run(flags + f' -c "{descriptor["file"]}" -o "{obj}"', cwd=BUILD, check=True, timeout=30)
        objects.append(f'"{obj.as_posix()}"')
    elif boot_check == "physical_failure":
        sources = ["rollback_failure"]
        command = board_command.split(" -o ")[0]
    elif boot_check:
        sources = ["boot_fixture"]
        command += f' -I"{ROOT / "main"}" -DBOOT_TEST_{boot_check.upper()}'
    for name in sources:
        src = ROOT / "tests" / (name + ".c")
        obj = tmp / (name + ".o")
        test_command = units[ROOT / "components/connectivity/ota_transfer.c"]["command"].split(" -o ")[0] if name == "test_ota_transfer" else command
        if name == "resources":
            test_command = units[ROOT / "components/connectivity/status.c"]["command"].split(" -o ")[0]
            if mock:
                test_command += " -DRESOURCE_QEMU"
        subprocess.run(test_command + f' -I"{board}" {gpio_include} {nvs_include} -UNDEBUG -Werror -c "{src}" -o "{obj}"',
                       cwd=BUILD, check=True, timeout=30)
        objects.append(f'"{obj.as_posix()}"')

    # Cu Ninja pe Windows, CMake transmite obiectele și bibliotecile printr-un fișier .rsp.
    ninja = (BUILD / "build.ninja").read_text(encoding="utf-8")
    rule = ninja[ninja.index("build Ceas_ESP32.elf:"):].split("\n\n")[0]
    inputs = rule.splitlines()[0].split(" | ")[0].split()[3:]
    options = dict(re.findall(r"^  (\w+) = (.*)$", rule, re.M))
    flags = re.sub(r"-Wl,--(?:Map=\S+|cref)\b", "", options["LINK_FLAGS"])
    wrapped = ("xQueueGenericSend", "clock_io_apply", "clock_core_take_frame",
               "gpio_set_level", "gpio_config", "i2c_new_master_bus", "i2c_master_bus_reset",
               "i2c_master_probe", "clock_io_poll_display", "i2c_master_bus_add_device", "i2c_master_transmit",
               "sensors_poll", "board_wire_init", "board_wire_reset", "board_wire_write",
               "board_wire_ready", "board_wire_read", "board_light_read", "clock_io_separator",
               "esp_ota_get_running_partition", "esp_ota_get_boot_partition", "esp_ota_get_next_update_partition",
               "esp_ota_begin", "esp_ota_write", "esp_ota_end", "esp_ota_abort", "esp_ota_set_boot_partition", "esp_image_verify")
    if workshop:
        wrapped = ("clock_tasks_start",)
    if separator:
        wrapped = ("clock_core_step",)
        if light:
            wrapped += ("clock_core_set_light",)
        if fault and not mock:
            wrapped += ("board_wire_reset",)
        if mock:
            wrapped += ("clock_io_poll_display", "ledc_timer_config", "ledc_channel_config",
                        "ledc_set_duty", "ledc_update_duty", "board_light_read")
            if temperature:
                wrapped += ("board_wire_init", "board_wire_reset", "board_wire_write",
                            "board_wire_ready", "board_wire_read")
    if mock and not separator and not menu:
        wrapped += ("i2c_new_master_bus", "i2c_master_probe", "i2c_master_bus_add_device",
                    "i2c_master_transmit", "i2c_master_bus_rm_device", "i2c_del_master_bus",
                    "vTaskDelay")
    if menu:
        wrapped = ("clock_core_step",)
    if menu and mock:
        wrapped += ("board_light_read", "sensors_poll", "clock_io_poll_display", "board_buttons_read")
    if provision:
        wrapped = ("clock_tasks_start",)
    if boot_check == "resources":
        wrapped = ("buttons_poll", "status_send", "ota_transfer_write")
        if mock:
            wrapped += ("connectivity_start", "sensors_poll", "board_light_read", "clock_io_poll_display",
                        "clock_io_separator", "board_buttons_read")
    elif boot_check == "display_fault":
        wrapped = ("boot_check_finish", "i2c_master_probe")
        if mock:
            wrapped += ("connectivity_start", "sensors_poll", "board_light_read", "clock_io_separator",
                        "board_display_bus_open", "i2c_master_bus_reset", "i2c_master_bus_add_device",
                        "i2c_master_transmit")
    elif boot_check == "sensor_fault":
        wrapped = ("boot_check_finish", "test_session_poll", "board_wire_reset")
        if mock:
            wrapped += ("connectivity_start", "connectivity_time_snapshot", "board_light_read", "board_buttons_read",
                        "clock_io_poll_display", "clock_io_separator", "board_wire_init",
                        "board_wire_read", "board_wire_ready", "board_wire_write")
    elif boot_check == "temperature_format":
        wrapped = ("clock_tasks_start",)
    elif boot_check == "physical_interrupted":
        wrapped = ("boot_check_begin",)
    elif boot_check == "physical_failure":
        wrapped = ("board_init",)
    elif boot_check:
        wrapped = ("connectivity_start", "connectivity_driver_status", "board_init", "clock_tasks_start",
                   "sensors_poll", "board_light_read", "clock_io_poll_display", "clock_io_separator")
    args = [options["FLAGS"], flags, *(f"-Wl,--wrap={name}" for name in wrapped), *inputs, *objects,
            options["LINK_PATH"], options["LINK_LIBRARIES"]]
    response = tmp / "frames.rsp"
    response.write_text("\n".join(args), encoding="utf-8")
    elf, app = tmp / "frames.elf", tmp / "frames.bin"
    subprocess.run([linker, "@" + str(response), "-o", elf], cwd=BUILD, check=True, timeout=30)

    # Copiem numai parametrii de conversie ELF. Nu executăm comenzi de programare.
    cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
    python = re.search(r"^PYTHON:\w+=(.*)$", cache, re.M)[1]
    convert = next(line for line in ninja.splitlines()
                   if " elf2image " in line and "Ceas_ESP32.elf" in line)
    params = convert.split(" elf2image ")[1].split(" -o ")[0].split()
    subprocess.run([python, "-B", "-m", "esptool", "--chip", "esp32c3", "elf2image",
                    *params, "-o", app, elf], cwd=tmp, check=True, timeout=30)
    return app, compiler


def ota_record(sequence, state):
    # Formatul esp_ota_select_entry_t și CRC-ul din otatool.py (ESP-IDF).
    crc = binascii.crc32(struct.pack("<I", sequence), 0xffffffff) & 0xffffffff
    return struct.pack("<I20sII", sequence, b"\xff" * 20, state, crc)


def simulate(tmp, app, compiler, workshop=False, timeout=8):
    qemu = shutil.which("qemu-system-riscv32")
    if not qemu:
        tools = next((p for p in compiler.parents if p.name == "tools"), None)
        if tools:
            qemu = next(tools.glob("qemu-riscv32/*/qemu/bin/qemu-system-riscv32.exe"), None)
    if not qemu:
        raise SystemExit("Nu am găsit qemu-system-riscv32 în PATH sau în instrumentele ESP-IDF.")
    layout = read_json("flasher_args.json")
    # Cu verificarea semnăturii activă, QEMU primește o aplicație semnată cu
    # o cheie temporară de probă; imaginea normală și cheia reală nu sunt folosite.
    signed_config = "CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT=y" in (ROOT / "sdkconfig").read_text(encoding="utf-8-sig")
    if signed_config:
        cache = (BUILD / "CMakeCache.txt").read_text(encoding="utf-8")
        python = re.search(r"^PYTHON:\w+=(.*)$", cache, re.M)[1]
        key, signed = tmp / "qemu_test_key.pem", tmp / "qemu_signed.bin"
        subprocess.run([python, "-B", "-m", "espsecure", "generate-signing-key", "--version", "2",
                        "--scheme", "rsa3072", key], cwd=tmp, check=True, timeout=30)
        subprocess.run([python, "-B", "-m", "espsecure", "sign-data", "--version", "2",
                        "--keyfile", key, "--output", signed, app], cwd=tmp, check=True, timeout=30)
        app = signed
    flash = tmp / "flash.bin"
    with flash.open("wb") as stream:
        stream.write(b"\xff" * (4 * 1024 * 1024))
        for address, name in layout["flash_files"].items():
            stream.seek(int(address, 16))
            stream.write((app if name == layout["app"]["file"] else BUILD / name).read_bytes())
        if signed_config:
            # Regresiile obișnuite pornesc o aplicație deja validată. Prima pornire
            # și rollback-ul real al bootloaderului sunt probate separat.
            stream.seek(int(layout["otadata"]["offset"], 16))
            stream.write(ota_record(1, 2))

    args = [qemu, "-machine", "esp32c3", "-display", "none", "-monitor", "none",
            "-nic", "none", "-serial", "stdio", "-no-reboot", "-drive", f"file={flash},if=mtd,format=raw"]
    with subprocess.Popen(args, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW) as proc:
        try:
            log = proc.communicate(timeout=timeout)[0]
        except subprocess.TimeoutExpired:
            proc.terminate()
            log = proc.communicate(timeout=5)[0]
    if workshop:
        return log
    if signed_config and f"SIM OTA RSA LENGTH {app.stat().st_size}".encode() not in log:
        raise RuntimeError("Lungimea imaginii semnate nu a fost confirmată în QEMU.")
    expected = (b"SIM T1.08 OK", b"SIM T1.01 OK", b"SIM T1.02 OK", b"SIM T1.05 OK", b"Primul cadru primit", b"Diagnostic Ceas_ESP32",
                b"ESP_ERR_NOT_FOUND", b"ESP_FAIL", b"Mai multe adrese active",
                b"0x70-0x77", b"SIM T2.01 OK", b"SIM T2.03 OK", b"SIM P11 OK",
                b"SIM T2.05 OK", b"SIM T3.02 OK", b"SIM T3.04 OK", b"SIM T3.05 OK", b"SIM T3.06 OK", b"SIM T4.02 INPUT OK", b"SIM T4.04 INPUT OK",
                b"Configurare Wi-Fi indisponibila (ESP_ERR_INVALID_STATE)", b"SIM T4.06 TIME OK", b"SIM T5.04 OK", b"SIM T6.01 INPUT OK", b"SIM T6.06 STATUS OK", b"SIM T6.07 HARDWARE OK", b"SIM T7.02 AUTH OK", b"SIM T7.03 TRANSFER OK")
    addresses = [b"0x73", b"0x73", b"0x71", b"0x77", b"0x73", b"0x73", b"0x70", b"0x70"]
    # Testul cu timp injectat verifică exact 2 s. Aici includem și latența planificării QEMU.
    # Proba OTA suspendă control_task, deci primul mesaj poate fi întârziat.
    steady_log = log.partition(b"SIM T7.03 TRANSFER OK")[2]
    readings = [int(t) for t in re.findall(rb"\((\d+)\) clock: DS18B20 -162/16 C", steady_log)]
    if (any(log.count(marker) != 1 for marker in expected)
            or len(readings) < 2
            or any(not 2000 <= b - a <= 2250 for a, b in zip(readings, readings[1:]))
            or log.count(b"ESP_ERR_TIMEOUT") != 3
            or re.findall(rb"ACK I2C la (0x[0-9A-F]+)", log) != addresses
            or re.search(rb"panic|abort\(|assert failed|Guru Meditation|^E \(", log, re.M)):
        raise RuntimeError(log.decode("utf-8", errors="replace"))
    print("T1.01 OK - 3 cadre scrise, 1 primit. Limite verificate, termen respectat.")
    print("T1.02 / T1.08 OK - I2C, recuperare la 0x70, animatie, ora, data.")
    print("T1.05 OK - 1024 modele, cadru mixt, U1: 8 = F8 03, dp = 00 04.")
    print("T2.01 OK - DS18B20, CRC, timeout, reconectare, sample_q.")
    print("T2.03 OK - offset, rotunjire, segmente, eroare.")
    print("T2.05 OK - ADC, filtrare, histerezis, curbe, limite.")
    print("T3.02 OK - cicluri, durate, pagini manuale si reluare.")
    print("T3.04 OK - contacte, gesturi, accelerare, pagini.")
    print("T3.05 OK - meniu, validare si anulare.")
    print("T3.06 OK - NVS, revizii, reincarcare.")
    print("T4.02 OK - validarea corpului cererii.")
    print("T4.04 OK - IPv4, masca, gateway, DNS, hostname si revizii.")
    print("T4.06 OK - UTC, ora Romaniei, timp valid si avans monoton.")
    print("T5.04 OK - moduri, DST, amanare, NVS si comenzi alarma.")
    print("T6.01 OK - decodare si validare setari publice.")
    print("T6.06 OK - temperaturi, valori indisponibile, erori si date vechi.")
    print("T6.07 OK - secvente, termen buzzer, oprire, prioritate si rezultate.")
    print("T7.02 OK - confirmare noua, anulare, expirare si autorizare unica.")
    print("T7.03 OK - blocuri, digest, semnatura simulata, slot inactiv si repornire conditionata.")


if __name__ == "__main__":
    project = read_json("project_description.json")
    config = (ROOT / "sdkconfig").read_text(encoding="utf-8-sig")
    flash_size = read_json("flasher_args.json")["flash_settings"]["flash_size"]
    signed_layout = (flash_size == "keep" and "CONFIG_SECURE_SIGNED_APPS_NO_SECURE_BOOT=y" in config
                     and 'CONFIG_ESPTOOLPY_FLASHSIZE="4MB"' in config
                     and (BUILD / "Ceas_ESP32.bin").read_bytes()[3] >> 4 == 2)
    if (Path(project["project_path"]) != ROOT or project["target"] != "esp32c3"
            or (flash_size != "4MB" and not signed_layout)):
        raise SystemExit("Proba necesită compilarea locală Ceas_ESP32 pentru ESP32-C3 cu 4 MiB.")
    with tempfile.TemporaryDirectory(prefix="ceas_qemu_") as folder:
        simulate(Path(folder), *link_test(Path(folder)))
