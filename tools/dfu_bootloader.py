#!/usr/bin/env python3
"""Flash a bootloader only when the DFU device explicitly exposes internal Flash.

This is a host-side tool. It does NOT bypass read/write protection, and it
cannot make a QSPI-only NumWorks DFU interface program 0x08000000.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys
from datetime import datetime, timezone

BASE = 0x08000000
SIZE = 0x20000
DEFAULT_DEVICE = "0483:a291"
DFU_ENTRY = re.compile(
    r'Found DFU:\s*\[([0-9a-f]{4}):([0-9a-f]{4})\].*?alt=(\d+),\s*name="([^"]+)"',
    re.IGNORECASE,
)


def run(*args, capture=False):
    cmd = ["dfu-util", *args]
    print("+", " ".join(cmd), flush=True)
    try:
        p = subprocess.run(cmd, check=True, text=True, capture_output=capture)
    except FileNotFoundError:
        sys.exit("Erreur : dfu-util est introuvable.")
    except subprocess.CalledProcessError as e:
        if e.stdout:
            print(e.stdout, file=sys.stderr)
        if e.stderr:
            print(e.stderr, file=sys.stderr)
        sys.exit(f"Erreur dfu-util (code {e.returncode}). Aucune protection n'a ete contournee.")
    if capture:
        return p.stdout + "\n" + p.stderr
    return ""


def find_internal_flash(device, serial):
    listing = run("-l", capture=True)
    print(listing)
    entries = DFU_ENTRY.findall(listing)
    matching = [
        (int(alt), name)
        for vid, pid, alt, name in entries
        if f"{vid.lower()}:{pid.lower()}" == device.lower()
        and re.search(r"@Internal Flash\s*/\s*0x08000000\s*/", name, re.I)
    ]
    if len(matching) != 1:
        sys.exit(
            "Arret securite : aucune interface DFU unique n'annonce explicitement "
            "la Flash interne a 0x08000000. Sur une N0120 dont le DFU n'expose "
            "que 0x90000000 (QSPI) et 0x24000000 (RAM), le bootloader interne "
            "ne peut PAS etre flashe par ce chemin. Aucun flash effectue."
        )
    if serial is None:
        # Do not silently choose between two identical connected boards.
        same_alt = [
            (vid, pid, alt) for vid, pid, alt, _ in entries
            if f"{vid.lower()}:{pid.lower()}" == device.lower()
            and int(alt) == matching[0][0]
        ]
        if len(same_alt) > 1:
            sys.exit("Plusieurs appareils DFU identiques : fournissez --serial.")
    return matching[0][0]


def verify_image(path):
    if not path.is_file():
        sys.exit(f"Fichier absent : {path}")
    data = path.read_bytes()
    if len(data) != SIZE:
        sys.exit(f"Taille invalide : {len(data)} octets (attendu : {SIZE}).")
    sp = int.from_bytes(data[:4], "little")
    reset = int.from_bytes(data[4:8], "little")
    valid_sp = (0x20000000 <= sp < 0x20020000
                or 0x24000000 <= sp < 0x24080000
                or 0x30000000 <= sp < 0x30080000)
    valid_reset = bool(reset & 1) and BASE <= (reset & ~1) < BASE + SIZE
    if not (valid_sp and valid_reset):
        sys.exit(
            f"Table des vecteurs non plausible (SP=0x{sp:08X}, "
            f"RESET=0x{reset:08X}). Refus de flasher."
        )
    sha = hashlib.sha256(data).hexdigest()
    print(f"Image : {path} | {SIZE} octets | SHA256={sha}")
    return data, sha


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--device", default=DEFAULT_DEVICE,
                        help="VID:PID DFU, par defaut 0483:a291 (ROM ST souvent 0483:df11)")
    parser.add_argument("--serial", help="Numero de serie USB si plusieurs appareils")
    parser.add_argument("--image", type=Path, help="Fichier bootloader .bin de 128 Kio")
    parser.add_argument("--write", action="store_true",
                        help="Autoriser la programmation apres sauvegarde")
    parser.add_argument("--confirm-sha256",
                        help="SHA256 complet a confirmer pour activer --write")
    parser.add_argument("--backup-dir", type=Path, default=Path("backups"))
    args = parser.parse_args()
    if not re.fullmatch(r"[a-fA-F0-9]{4}:[a-fA-F0-9]{4}", args.device):
        parser.error("--device doit etre sous la forme VID:PID")
    if args.write and args.image is None:
        parser.error("--write necessite --image")
    if args.write and not args.confirm_sha256:
        parser.error("--write necessite --confirm-sha256")
    data = sha = None
    if args.image is not None:
        data, sha = verify_image(args.image)
    if args.write and sha.lower() != args.confirm_sha256.lower():
        sys.exit("Empreinte de confirmation incorrecte. Aucun flash effectue.")

    alt = find_internal_flash(args.device, args.serial)
    print(f"DFU interne trouve, alt={alt}, base=0x{BASE:08X}")
    if not args.write:
        print("Mode verification uniquement : aucune ecriture. "
              "Ajoutez --write --confirm-sha256 <empreinte> pour programmer.")
        return

    common = ["-d", args.device, "-a", str(alt)]
    if args.serial:
        common.extend(["-S", args.serial])
    args.backup_dir.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    backup = args.backup_dir / f"bootloader-before-dfu-{stamp}.bin"
    if backup.exists():
        sys.exit(f"Sauvegarde deja existante : {backup}")
    print(f"Sauvegarde obligatoire dans {backup}...")
    run(*common, "-s", f"0x{BASE:08X}:{SIZE}", "-U", str(backup))
    original = backup.read_bytes()
    if len(original) != SIZE:
        sys.exit("Sauvegarde incomplete : programmation interdite.")
    if original == data:
        print("L'image cible est deja installee, aucune ecriture.")
        return

    print("ATTENTION : programmation de la Flash INTERNE, risque de brick.")
    run(*common, "-s", f"0x{BASE:08X}", "-D", str(args.image))

    verify_path = args.backup_dir / f"bootloader-after-dfu-{stamp}.bin"
    run(*common, "-s", f"0x{BASE:08X}:{SIZE}", "-U", str(verify_path))
    actual = verify_path.read_bytes()
    if actual != data:
        sys.exit("ECHEC CRITIQUE : verification apres ecriture differente ! "
                 "NE REDEMARREZ PAS. Recuperation materielle peut etre necessaire.")
    print("OK : relecture identique au bootloader fourni.")


if __name__ == "__main__":
    main()
