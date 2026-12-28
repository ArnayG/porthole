"""Produce one installable ESP32-S3 binary from the three ESP-IDF outputs."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
FIRMWARE = ROOT / "firmware"
BUILD = FIRMWARE / "build"
DEST = ROOT / "install"
APP_OFFSET = 0x10000
APP_LIMIT = 0xC00000


def check(condition, message):
    if not condition:
        raise SystemExit(message)


def validate_segment(image, name):
    check(len(image) > 256 and image[0] == 0xE9, f"Bad {name} header")
    check(image[2:4] == b"\x02\x4f", f"Expected DIO, 16 MB, 80 MHz for {name}")
    check(int.from_bytes(image[12:14], "little") == 9, f"{name} targets another chip")
    check(image[23] == 1 and hashlib.sha256(image[:-32]).digest() == image[-32:],
          f"Bad {name} digest")


def main():
    config = (FIRMWARE / "sdkconfig").read_text()
    for guard in ("CONFIG_BT_NIMBLE_NVS_PERSIST", "CONFIG_BT_NIMBLE_SM_SC_DEBUG_KEYS",
                  "CONFIG_ESP_WIFI_NVS_ENABLED", "CONFIG_ESP_PHY_CALIBRATION_AND_DATA_STORAGE",
                  "CONFIG_ESP_COREDUMP_ENABLE_TO_FLASH"):
        check(f"\n{guard}=y" not in config, f"Unsafe option enabled: {guard}")
    for guard in ("CONFIG_SPIRAM_MODE_OCT", "CONFIG_ESP_BROWNOUT_DET",
                  "CONFIG_BT_NIMBLE_ENABLED", "CONFIG_BT_NIMBLE_SM_SC",
                  "CONFIG_BT_NIMBLE_ROLE_PERIPHERAL", "CONFIG_BT_CONTROLLER_ENABLED",
                  "CONFIG_STDATOMIC_S32C1I_SPIRAM_WORKAROUND",  # BLE queue counters in PSRAM
                  "CONFIG_BT_NIMBLE_GATT_SERVER",
                  "CONFIG_ESPTOOLPY_FLASHSIZE_16MB", "CONFIG_UAC_SUPPORT_MACOS"):
        check(f"\n{guard}=y" in config, f"Missing option: {guard}")
    for key, val in {"SAMPLE_RATE":48000, "SPEAKER_CHANNEL_NUM":2,
                     "BIT_RESOLUTION":16, "MIC_CHANNEL_NUM":0}.items():
        check(f"\nCONFIG_UAC_{key}={val}\n" in config, f"Unexpected audio setting {key}")
    args = json.loads((BUILD / "flasher_args.json").read_text())
    check(args["extra_esptool_args"]["chip"] == "esp32s3", "Wrong target")
    parts = {int(k, 0): (BUILD / v).read_bytes() for k,v in args["flash_files"].items()}
    check(sorted(parts) == [0, 0x8000, APP_OFFSET], "Unexpected image layout")
    boot, table, app = (parts[k] for k in sorted(parts))
    validate_segment(boot, "bootloader")
    validate_segment(app, "app")
    check(b"RIG PASS" not in app, "Refusing to package a peripheral test build")
    check(len(app) <= APP_LIMIT, "App overlaps end of its partition")
    check(struct.unpack("<HBBII", table[:12]) == (0x50AA, 0, 0, APP_OFFSET, APP_LIMIT)
          and table[32:34] == b"\xeb\xeb" and table[64:] == b"\xff"*(len(table)-64),
          "Expected one factory app and no data partitions")
    check(hashlib.md5(table[:32]).digest() == table[48:64], "Invalid partition digest")
    art = (FIRMWARE/"main"/"atlas.bin").read_bytes()
    check(art in app, "Stale atlas. Rebuild the application.")
    check(len(art) + 480*320*2 + 24*1024 < 7*1024**2, "Less than 1 MiB PSRAM headroom")
    # ESP_WIFI_ENABLED is a hidden SoC capability in IDF 5.5. Check the
    # functions the linker actually retained in this executable.
    nm = subprocess.check_output(["xtensa-esp32s3-elf-nm", "--defined-only",
                                  BUILD / "porthole.elf"], text=True)
    symbols = {line.split()[-1] for line in nm.splitlines() if line.split()}
    for expected in ("esp_bt_controller_init", "ble_gap_adv_start", "ble_sm_inject_io",
                     "ble_gatts_chr_updated", "tud_connect",
                     "__wrap_tud_descriptor_configuration_cb"):
        check(expected in symbols, f"Missing {expected}")
    forbidden = {"esp_wifi_init", "esp_wifi_start", "esp_wifi_connect", "httpd_start",
                 "nvs_flash_init", "nvs_set_blob", "esp_flash_write", "esp_flash_erase_region"}
    check(symbols.isdisjoint(forbidden), f"Unexpected runtime feature {symbols & forbidden}")
    check(bytes.fromhex("0902980002010080fa080b000201002000") in app and
          b"Porthole Speaker\x00" in app, "Missing USB speaker configuration")
    check(len(app)+APP_OFFSET <= 16*1024**2 and b"Porthole %02X%02X" in app,
          "Invalid Bluetooth install image")
    merged = bytearray()
    for offset, data in sorted(parts.items()):
        check(len(merged) <= offset, "Overlapping segments")
        merged.extend(b"\xff" * (offset-len(merged)))
        merged.extend(data)
    DEST.mkdir(exist_ok=True)
    target = DEST / "Porthole.bin"
    target.write_bytes(merged)
    digest = hashlib.sha256(merged).hexdigest()
    (DEST/"Porthole.sha256").write_text(f"{digest}  {target.name}\n")
    print(f"App {len(app):,} bytes. Free in app partition {APP_LIMIT-len(app):,} bytes.")
    print(f"Combined {len(merged):,} bytes. SHA-256 {digest}")


if __name__ == "__main__":
    main()
