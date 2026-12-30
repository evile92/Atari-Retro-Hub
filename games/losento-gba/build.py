import glob
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT_ROM = os.path.join(REPO_ROOT, "public", "roms", "losento.gba")


def find_tool(name: str) -> str:
    found = shutil.which(name)
    if found:
        return found
    patterns = [
        os.path.join(os.environ.get("LOCALAPPDATA", ""), "arm-gcc", "**", "bin", name + ".exe"),
        r"C:\Program Files (x86)\Arm GNU Toolchain*\**\bin\\" + name + ".exe",
        r"C:\Program Files\Arm GNU Toolchain*\**\bin\\" + name + ".exe",
        r"C:\Program Files (x86)\GNU Arm Embedded Toolchain\**\bin\\" + name + ".exe",
        r"C:\Program Files\GNU Arm Embedded Toolchain\**\bin\\" + name + ".exe",
    ]
    for pat in patterns:
        matches = glob.glob(pat, recursive=True)
        if matches:
            return matches[0]
    raise FileNotFoundError(f"Could not find {name}.exe in PATH or Program Files.")


def run(cmd: list[str]) -> None:
    print("+", " ".join(cmd))
    res = subprocess.run(cmd, cwd=HERE)
    if res.returncode != 0:
        sys.exit(res.returncode)


def fix_gba_checksum(rom_path: str) -> None:
    with open(rom_path, "rb") as f:
        data = bytearray(f.read())

    if len(data) < 0xC0:
        raise ValueError(f"ROM too small ({len(data)} bytes)")

    if data[0xB2] != 0x96:
        raise ValueError(f"Invalid GBA fixed header byte at 0xB2: 0x{data[0xB2]:02X}")

    chk = 0
    for b in data[0xA0:0xBD]:
        chk = (chk - b) & 0xFF
    chk = (chk - 0x19) & 0xFF
    data[0xBD] = chk

    # Pad to a neat 64KB boundary (or minimum 128KB) for clean flash-cart/emulator detection
    target_size = max(128 * 1024, ((len(data) + 0xFFFF) // 0x10000) * 0x10000)
    if len(data) < target_size:
        data.extend(b"\xFF" * (target_size - len(data)))

    with open(rom_path, "wb") as f:
        f.write(data)

    print(f"Header checksum fixed: 0x{chk:02X}, final size: {len(data)} bytes ({len(data)//1024} KB)")


def main() -> None:
    gcc = find_tool("arm-none-eabi-gcc")
    objcopy = find_tool("arm-none-eabi-objcopy")

    os.makedirs(os.path.dirname(OUT_ROM), exist_ok=True)
    elf = os.path.join(HERE, "losento.elf")
    crt0_o = os.path.join(HERE, "crt0.o")
    main_o = os.path.join(HERE, "main.o")
    raw_rom = os.path.join(HERE, "losento.gba")

    flags = ["-mcpu=arm7tdmi", "-mtune=arm7tdmi", "-marm", "-O2", "-ffreestanding", "-nostdlib", "-Wall", "-Wextra"]

    run([gcc, "-c", "crt0.s", "-o", crt0_o])
    run([gcc] + flags + ["-c", "main.c", "-o", main_o])
    run([gcc, "-nostdlib", "-T", "gba.ld", crt0_o, main_o, "-o", elf])
    run([objcopy, "-O", "binary", elf, raw_rom])

    fix_gba_checksum(raw_rom)
    shutil.copy2(raw_rom, OUT_ROM)
    print(f"Copied ROM to: {OUT_ROM}")


if __name__ == "__main__":
    main()
