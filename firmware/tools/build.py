#!/usr/bin/env python3
"""Builds the firmware without PlatformIO, whose servers are not reachable everywhere.

  tools/build.py OUT [-DNAME=1 ...]      set SENTRY_TC to the folder that holds the tools

SENTRY_TC needs: core/esp32-core-3.3.13, libs/esp32-arduino-libs and xt/xtensa-esp-elf, all from Espressif's
GitHub releases, and lgfx, a clone of LovyanGFX at the commit named in platformio.ini.
"""
import hashlib, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TC = Path(os.environ.get("SENTRY_TC", "/tmp/tc"))
CORE, SDK, LGFX = TC / "core/esp32-core-3.3.13", TC / "libs/esp32-arduino-libs/esp32", TC / "lgfx"
BIN = TC / "xt/xtensa-esp-elf/bin/xtensa-esp32-elf-"
FW = Path(__file__).resolve().parent.parent
OUT = Path(sys.argv[1]).resolve()
EXTRA = sys.argv[2:]
OBJ = OUT / "obj"
OBJ.mkdir(parents=True, exist_ok=True)

LIBS = ["WiFi", "Network", "WebServer", "DNSServer", "AsyncUDP", "Preferences", "Update", "SD", "FS", "SPI", "Wire", "ESPmDNS", "Hash", "NetworkClientSecure"]
used = [CORE / "libraries" / l / "src" for l in LIBS if (CORE / "libraries" / l / "src").exists()]
inc = [CORE / "cores/esp32", CORE / "variants/esp32", *used, LGFX / "src"]

base = ["-DF_CPU=240000000L", "-DARDUINO=10812", "-DARDUINO_ESP32_DEV", "-DARDUINO_ARCH_ESP32", '-DARDUINO_BOARD="ESP32_DEV"',
        '-DARDUINO_VARIANT="esp32"', "-DARDUINO_PARTITION_min_spiffs", '-DARDUINO_HOST_OS="linux"', '-DARDUINO_FQBN="x"', "-DESP32=ESP32",
        "-DCORE_DEBUG_LEVEL=0", "-DARDUINO_USB_CDC_ON_BOOT=0", f"@{SDK}/flags/defines", "-iprefix", f"{SDK}/include/",
        f"@{SDK}/flags/includes", f"-I{SDK}/dio_qspi/include", *[f"-I{i}" for i in inc]]

src = sorted((FW / "src").rglob("*.cpp"))
lib = [p for d in used for p in sorted(d.rglob("*.c*")) if p.suffix in (".c", ".cpp")]
lib += [p for p in sorted((CORE / "cores/esp32").rglob("*")) if p.suffix in (".c", ".cpp", ".S")]
lg = LGFX / "src/lgfx"
lib += [p for p in sorted(lg.rglob("*.c*")) if p.suffix in (".c", ".cpp") and "platforms/" not in str(p)]


def newest(dep):
    try:
        text = dep.read_text().replace("\\\n", " ").split(":", 1)[1]
        return max(os.stat(f).st_mtime for f in text.split())
    except (OSError, IndexError, ValueError):
        return float("inf")


def compile_one(p):
    mine = p in mine_set
    flags = EXTRA if mine else []
    o = OBJ / (hashlib.md5((str(p) + "".join(flags)).encode()).hexdigest()[:12] + "-" + p.stem + ".o")
    d = o.with_suffix(".d")
    if o.exists() and newest(d) <= o.stat().st_mtime:
        return o
    kind = {".c": "c_flags", ".S": "S_flags"}.get(p.suffix, "cpp_flags")
    cc = f"{BIN}{'gcc' if p.suffix != '.cpp' else 'g++'}"
    cmd = [cc, "-MMD", "-c", f"@{SDK}/flags/{kind}", "-Wall" if mine else "-w", "-Os", "-Werror=return-type", *flags, *base, str(p), "-o", str(o)]
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=OUT)
    if r.stderr.strip():
        print(r.stderr[:6000], file=sys.stderr)
    if r.returncode:
        o.unlink(missing_ok=True)
        raise SystemExit(f"failed: {p}")
    return o


mine_set = set(src)
with ThreadPoolExecutor(os.cpu_count()) as ex:
    objs = list(ex.map(compile_one, src + lib))
n = len(src)
ar = OUT / "core.a"
ar.unlink(missing_ok=True)
subprocess.run([f"{BIN}ar", "crs", str(ar), *map(str, objs[n:])], check=True)
elf, app = OUT / "sentry.elf", OUT / "sentry.bin"
wraps = ["esp_panic_handler", "esp_bt_mem_release", "esp_bt_controller_mem_release", "esp_wifi_init"]
r = subprocess.run([f"{BIN}g++", f"-Wl,--Map={OUT}/sentry.map", f"-L{SDK}/lib", f"-L{SDK}/ld", f"-L{SDK}/dio_qspi",
                    *[f"-Wl,--wrap={w}" for w in wraps], f"@{SDK}/flags/ld_flags", f"@{SDK}/flags/ld_scripts", "-Wl,--start-group",
                    *map(str, objs[:n]), str(ar), f"@{SDK}/flags/ld_libs", "-Wl,--end-group", "-Wl,-EL", "-o", str(elf)],
                   capture_output=True, text=True, cwd=OUT)
if r.returncode:
    raise SystemExit(r.stderr[-5000:])
esptool = [sys.executable, "-I", "-m", "esptool", "--chip", "esp32"]
quiet = dict(check=True, stdout=subprocess.DEVNULL)
image = ["elf2image", "--flash-mode", "dio", "--flash-freq", "40m", "--flash-size", "4MB"]
subprocess.run([*esptool, *image, "--elf-sha256-offset", "0xb0", "-o", str(app), str(elf)], **quiet)
subprocess.run([*esptool, *image, "-o", str(OUT / "boot.bin"), str(SDK / "bin/bootloader_dio_40m.elf")], **quiet)
subprocess.run([sys.executable, str(CORE / "tools/gen_esp32part.py"), "-q", str(CORE / "tools/partitions/min_spiffs.csv"), str(OUT / "parts.bin")], check=True)
subprocess.run([*esptool, "merge-bin", "-o", str(OUT / "sentry-full.bin"), "--flash-mode", "keep", "--flash-freq", "keep", "--flash-size", "keep",
                "0x1000", str(OUT / "boot.bin"), "0x8000", str(OUT / "parts.bin"), "0xe000", str(CORE / "tools/partitions/boot_app0.bin"),
                "0x10000", str(app)], **quiet)
size, room = app.stat().st_size, 1966080
print(f"program {size} of {room} bytes, {room - size} free ({(room - size) / 1024:.0f} KB)")
