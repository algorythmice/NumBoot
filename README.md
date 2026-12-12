# NumBoot

[Français 🇫🇷](README_FR.md)

**Dual-boot selector for NumWorks N0120.** Choose between two operating systems at startup.

>[!WARNING]
>Wirehax was patched in Epsilon 26.4.0. Upgrading to 26.4.0 will
>permanently lock your calculator.

> [!CAUTION]
> Installation modifies the internal bootloader and both slots. It may permanently render the calculator unusable. Back up your data, prepare an ST-Link/SWD recovery solution, and never interrupt a flash operation.

## 1. Prerequisites and dependencies

### Windows — WSL

Open PowerShell as an administrator:

```powershell
wsl --install -d Ubuntu
```

Restart Windows if prompted, then open Ubuntu and create your Linux account.

To make USB devices accessible from WSL, install USBIPD in PowerShell:

```powershell
winget install --interactive --exact dorssel.usbipd-win
```

Follow the [WSL USB guide](https://learn.microsoft.com/fr-fr/windows/wsl/connect-usb) to connect your calculator to Ubuntu. After disconnecting the USB cable or changing modes, check that it is still accessible from WSL.

### Ubuntu / Debian (native Linux or WSL)

Run all the following commands in the Linux terminal:

```bash
sudo apt update
sudo apt install -y git build-essential clang lld llvm python3 dfu-util libudev-dev libusb-1.0-0-dev pkg-config curl
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source "$HOME/.cargo/env"
```

## 2. Download the projects

```bash
git clone https://github.com/NumCrack/Wirehax.git
git clone https://github.com/algorythmice/NumBoot.git
cd Wirehax
cargo build --release
cd ..
```

### If Wirehax does not work

On my calculator, I had to use the fix provided in `NumBoot/fix_wirehax/v20_24.rs`.

Keep the original `Wirehax/src/boot/v20_24.rs` file, replace it with the provided fix, then rebuild Wirehax with `cargo build --release`. This fix is not universal.

## 3. Back up the original firmware

Hold **6**, press **RESET** on the back of the calculator, then release **6**. Connect it via USB.

From the parent directory of both projects:

```bash
cd NumBoot
mkdir -p backups
sudo ../Wirehax/target/release/wirehax dump -o backups/stock_bootloader_orig.bin -a 0x08000000 -s 0x20000
sudo dfu-util -i 0 -a 0 -s 0x90000000:0x400000 -U backups/backup-slot-a.bin
sudo dfu-util -i 0 -a 0 -s 0x90400000:0x400000 -U backups/backup-slot-b.bin
```

| Backup | Expected size |
| --- | ---: |
| Internal bootloader | 128 KiB |
| Slot A | 4 MiB |
| Slot B | 4 MiB |

Keep these files in a safe place. Stop if a backup fails.

## 4. Prepare the bootloader

The modified bootloader available in the [Releases](https://github.com/algorythmice/NumBoot/releases) has been tested and verified on an **N0120 revision 4.30**.

You can also use the `patch_bootloader.py` script with your own backup:

```bash
python3 patch_bootloader.py backups/stock_bootloader_orig.bin build/patched_bootloader.bin
```

> [!WARNING]
> The script is specific to a particular bootloader version. Do not force it to run if the compatibility check fails.

## 5. Flash the modified bootloader

The replacement program is located in `Wirehax/examples/overwrite_bootloader`. It uses the modified bootloader binary.

From the NumBoot directory (check the paths according to your version of Wirehax):

```bash
cd ../Wirehax
mkdir -p firmware
cp ../NumBoot/build/patched_bootloader.bin firmware/bootloader.bin
cd examples/overwrite_bootloader
make clean && make
```

Put the calculator back into DFU mode using **6 + RESET**, then:

```bash
sudo make flash
cd ../..

cargo run --release boot
#try in powershell if it dosent work
```

Wait for the rewrite to finish before returning to DFU mode.

## 6. Build and flash NumBoot

Return to the NumBoot directory:

```bash
make clean
make MODE=prod
```

The generated selector is `build/prod_slota/num_boot.bin`.

### Selector and Slot A OS

Return to DFU mode before continuing if the calculator has exited this mode.

Slot A requires firmware specifically built or relocated for its new address. Simply renaming or moving a standard Epsilon firmware is not enough.
A specially relocated version of Epsilon 24.5 for Slot A is available in the [Releases](https://github.com/algorythmice/NumBoot/releases).

Flash the selector, then the Slot A firmware:

```bash
sudo dfu-util -i 0 -a 0 -s 0x90000000 -D build/prod_slota/num_boot.bin
sudo dfu-util -i 0 -a 0 -s 0x90020000 -D slot-a-modified-epsilon.bin
```

### Slot B OS

Replace the filename with that of your compatible firmware:

```bash
sudo dfu-util -i 0 -a 0 -s 0x90400000 -D os_b_au_choix.bin
```

## Optional: inspect / flash through existing DFU (without Wirehax)

A host utility is available in `tools/dfu_bootloader.py`. **It does not modify NumBoot firmware** or add a new USB DFU interface. It only works if the USB DFU device already exposes **internal Flash** at `0x08000000` with read/write permissions. An interface exposing only `0x90000000` (QSPI) and `0x24000000` (RAM), as seen on some N0120 units, **cannot** program the internal bootloader through this tool. It safely refuses to proceed.

Inspect without writing:

```bash
python3 tools/dfu_bootloader.py
python3 tools/dfu_bootloader.py --image build/patched_bootloader.bin
```

Only when internal DFU is exposed and writable, back up, program, and read back explicitly:

```bash
sha256sum build/patched_bootloader.bin
python3 tools/dfu_bootloader.py --image build/patched_bootloader.bin --write --confirm-sha256 FULL_SHA256
```

For STM32 ROM DFU using `0483:df11`, add `--device 0483:df11`. The tool requires an exact 128 KiB image with plausible vectors, the exact SHA-256 confirmation, a complete DFU backup before writing, and full readback comparison. **It does not bypass firmware or hardware protection**. SWD/ST-Link recovery should be available.

## 7. Memory layout

| Component | Address | Maximum space |
| --- | --- | ---: |
| Internal bootloader | `0x08000000` | 128 KiB |
| NumBoot | `0x90000000` | 128 KiB |
| Relocated Slot A OS | `0x90020000` | 3968 KiB |
| Slot B OS | `0x90400000` | 4 MiB |

## Warning and liability

NumBoot is an independent educational project intended for embedded systems research. It is not affiliated with NumWorks.

The software is provided as is, without warranty. To the extent permitted by law, the authors disclaim all liability for damage, bricking of the calculator, or data loss. Only use your own hardware, comply with licenses and examination rules, and do not redistribute proprietary firmware without permission.
