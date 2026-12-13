Import("env", "projenv")
import os
import subprocess

BOOTLOADER_OFFSETS = {
    "esp32": "0x1000",
    "esp32c3": "0x0",
    "esp32s3": "0x0",
}


def find_esptool_cmd(packages_dir, python_exe):
    candidates = [
        (os.path.join(packages_dir, "tool-esptool", "esptool.exe"), False, "merge-bin"),
        (os.path.join(packages_dir, "tool-esptool", "esptool"), False, "merge-bin"),
        (os.path.join(packages_dir, "tool-esptool", "esptool.py"), True, "merge-bin"),
        (os.path.join(packages_dir, "tool-esptoolpy", "esptool.py"), True, "merge_bin"),
    ]
    for path, via_python, subcmd in candidates:
        if os.path.isfile(path):
            base = [python_exe, path] if via_python else [path]
            return base, subcmd
    return None, None


def merge_bin(source, target, env):
    packages_dir = env.subst("$PROJECT_PACKAGES_DIR")
    esptool_cmd, merge_subcmd = find_esptool_cmd(packages_dir, env.subst("$PYTHONEXE"))
    if not esptool_cmd:
        print("merge_bin: esptool executable/script not found, skipping merged.bin")
        return

    board_config = env.BoardConfig()
    chip = board_config.get("build.mcu", "esp32")
    flash_mode = env.GetProjectOption("board_build.flash_mode", board_config.get("build.flash_mode", "dio"))
    flash_size = env.GetProjectOption("board_upload.flash_size", board_config.get("upload.flash_size", "4MB"))
    bootloader_offset = BOOTLOADER_OFFSETS.get(chip, "0x0")

    flash_args = esptool_cmd + [
        "--chip", chip,
        merge_subcmd,
        "-o", env.subst("$BUILD_DIR/merged.bin"),
        "--flash-mode", flash_mode,
        "--flash-freq", "40m",
        "--flash-size", flash_size,
        bootloader_offset, env.subst("$BUILD_DIR/bootloader.bin"),
        "0x8000", env.subst("$BUILD_DIR/partitions.bin"),
        "0xe000", os.path.join(
            packages_dir,
            "framework-arduinoespressif32",
            "tools",
            "partitions",
            "boot_app0.bin",
        ),
        "0x10000", env.subst("$BUILD_DIR/${PROGNAME}.bin"),
    ]
    result = subprocess.run(flash_args, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"merge_bin failed for {chip}: {result.stderr or result.stdout}")
        env.Exit(result.returncode)
    else:
        print(f"Created merged firmware: {env.subst('$BUILD_DIR/merged.bin')}")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", merge_bin)