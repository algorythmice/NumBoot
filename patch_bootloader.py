#!/usr/bin/env python3
"""
Patche le bootloader interne de la NumWorks N0120 (0x08000000, 128 Ko)
pour contourner la vérification de signature et autoriser le démarrage
du sélecteur Stage 2 (non signé) à 0x90000000.

Détail du patch :
  - Adresse Flash : 0x080075C4 (offset fichier : 0x075C4)
  - Avant : 2D E9 F0 41  (stmdb sp!, {r4, r5, r6, r7, r8, lr})
  - Après : 01 20 70 47  (movs r0, #1 ; bx lr)
"""

import argparse
import hashlib
import sys
from pathlib import Path

BOOTLOADER_SIZE = 0x20000  # 131 072 octets (128 Ko)
PATCH_OFFSET = 0x075C4     # 0x080075C4 - 0x08000000
ORIG_BYTES = bytes.fromhex("2DE9F041")
PATCH_BYTES = bytes.fromhex("01207047")

EXPECTED_ORIG_SHA256 = "73af937557cb1635fafc10fc829223b2b59556f4162f55f4eb4e4831a60c34b1"
EXPECTED_PATCHED_SHA256 = "87badbbac80ca80bab23d14cc67cacfacd4b564e5979a6dc84cbc7ce5704764a"


def patch_bootloader(input_path: Path, output_path: Path, force: bool = False) -> None:
    if not input_path.is_file():
        sys.exit(f"[Erreur] Fichier introuvable : {input_path}")

    raw = input_path.read_bytes()
    if len(raw) != BOOTLOADER_SIZE:
        sys.exit(
            f"[Erreur] Taille invalide : {len(raw)} octets "
            f"(attendu : {BOOTLOADER_SIZE} octets / 128 Ko)."
        )

    orig_sha = hashlib.sha256(raw).hexdigest()
    if orig_sha != EXPECTED_ORIG_SHA256 and not force:
        sys.exit(
            f"[Erreur] Empreinte SHA-256 inattendue pour le bootloader d'origine :\n"
            f"  Trouvé  : {orig_sha}\n"
            f"  Attendu : {EXPECTED_ORIG_SHA256}\n"
            f"Utilisez --force pour appliquer le patch malgré tout."
        )

    current = raw[PATCH_OFFSET : PATCH_OFFSET + len(ORIG_BYTES)]
    if current == PATCH_BYTES:
        sys.exit("[Info] Ce bootloader est déjà patché.")
    if current != ORIG_BYTES:
        sys.exit(
            f"[Erreur] Octets inattendus à l'offset 0x{PATCH_OFFSET:05X} (0x{0x08000000 + PATCH_OFFSET:08X}) :\n"
            f"  Trouvé  : {current.hex().upper()}\n"
            f"  Attendu : {ORIG_BYTES.hex().upper()}"
        )

    patched = bytearray(raw)
    patched[PATCH_OFFSET : PATCH_OFFSET + len(PATCH_BYTES)] = PATCH_BYTES
    patched_bytes = bytes(patched)
    patched_sha = hashlib.sha256(patched_bytes).hexdigest()

    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_bytes(patched_bytes)

    print(f"[OK] Bootloader patché avec succès -> {output_path} ({len(patched_bytes)} octets)")
    print(f"     Patch appliqué : 0x{0x08000000 + PATCH_OFFSET:08X} ({ORIG_BYTES.hex().upper()} -> {PATCH_BYTES.hex().upper()})")
    print(f"     SHA-256 sortie : {patched_sha}")
    if patched_sha == EXPECTED_PATCHED_SHA256:
        print("     Vérification   : Correspondance exacte avec patched_bootloader.bin")


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Patche le bootloader interne NumWorks N0120 (0x08000000) pour désactiver la vérification de signature."
    )
    parser.add_argument(
        "input",
        nargs="?",
        default="stock_bootloader_orig.bin",
        help="Chemin vers le dump du bootloader d'origine (défaut : stock_bootloader_orig.bin)",
    )
    parser.add_argument(
        "output",
        nargs="?",
        default="patched_bootloader.bin",
        help="Chemin du bootloader patché en sortie (défaut : patched_bootloader.bin)",
    )
    parser.add_argument(
        "--force",
        action="store_true",
        help="Ignorer la vérification du SHA-256 d'entrée (vérifie toujours les 4 octets cibles)",
    )
    args = parser.parse_args()
    patch_bootloader(Path(args.input), Path(args.output), force=args.force)


if __name__ == "__main__":
    main()
