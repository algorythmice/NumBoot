# NumBoot

[English 🇬🇧](README.md)

**Sélecteur dual-boot pour NumWorks N0120.** Choisissez entre deux systèmes d'exploitation au démarrage.

>[!WARNING]
>Le correctif pour wirehax a été intégré à la version Epsilon 26.4.0. La mise à jour vers la version 26.4.0
>bloquera définitivement votre calculatrice.

> [!CAUTION]
> L'installation modifie le bootloader interne et les deux slots. Elle peut rendre la calculatrice définitivement inutilisable. Sauvegardez vos données, prévoyez une solution de récupération ST-Link/SWD et n'interrompez jamais un flash.

## 1. Prérequis et dépendances

### Windows — WSL

Ouvrez PowerShell en administrateur :

```powershell
wsl --install -d Ubuntu
```

Redémarrez Windows si demandé, puis ouvrez Ubuntu et créez votre compte Linux.

Pour rendre les périphériques USB accessibles depuis WSL, installez USBIPD dans PowerShell :

```powershell
winget install --interactive --exact dorssel.usbipd-win
```

Suivez le [guide USB de WSL](https://learn.microsoft.com/fr-fr/windows/wsl/connect-usb) pour connecter votre calculatrice à Ubuntu. Après une déconnexion USB ou un changement de mode, vérifiez qu'elle est toujours accessible dans WSL.

### Ubuntu / Debian (Linux natif ou WSL)

Exécutez toutes les commandes suivantes dans le terminal Linux :

```bash
sudo apt update
sudo apt install -y git build-essential clang lld llvm python3 dfu-util libudev-dev libusb-1.0-0-dev pkg-config curl
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh
source "$HOME/.cargo/env"
```

## 2. Télécharger les projets

```bash
git clone https://github.com/NumCrack/Wirehax.git
git clone https://github.com/algorythmice/NumBoot.git
cd Wirehax
cargo build --release
cd ..
```

### Si Wirehax ne fonctionne pas

Sur ma calculatrice, j'ai dû utiliser le correctif fourni dans `NumBoot/fix_wirehax/v20_24.rs`.

Conservez le fichier original `Wirehax/src/boot/v20_24.rs`, remplacez-le par le correctif fourni puis recompilez Wirehax avec `cargo build --release`. Ce correctif n'est pas universel.

## 3. Sauvegarder le firmware d'origine

Maintenez **6**, appuyez sur **RESET** au dos de la calculatrice, puis relâchez **6**. Connectez-la en USB.

Depuis le dossier parent des deux projets :

```bash
cd NumBoot
mkdir -p backups
sudo ../Wirehax/target/release/wirehax dump -o backups/stock_bootloader_orig.bin -a 0x08000000 -s 0x20000
sudo dfu-util -i 0 -a 0 -s 0x90000000:0x400000 -U backups/backup-slot-a.bin
sudo dfu-util -i 0 -a 0 -s 0x90400000:0x400000 -U backups/backup-slot-b.bin
```

| Sauvegarde | Taille attendue |
| --- | ---: |
| Bootloader interne | 128 Kio |
| Slot A | 4 Mio |
| Slot B | 4 Mio |

Conservez ces fichiers en lieu sûr. Arrêtez-vous si une sauvegarde échoue.

## 4. Préparer le bootloader

Le bootloader modifié disponible dans les [Releases](https://github.com/algorythmice/NumBoot/releases) a été testé et vérifié sur une **N0120 révision 4.30**.

Vous pouvez également utiliser le script `patch_bootloader.py` avec votre propre sauvegarde :

```bash
python3 patch_bootloader.py backups/stock_bootloader_orig.bin build/patched_bootloader.bin
```

> [!WARNING]
> Le script est spécifique à une version du bootloader. Ne forcez pas son exécution si la vérification de compatibilité échoue.

## 5. Flasher le bootloader modifié

Le programme de remplacement se trouve dans `Wirehax/examples/overwrite_bootloader`. Il utilise le binaire du bootloader modifié.

Depuis le dossier NumBoot (vérifiez les chemins selon votre version de Wirehax) :

```bash
cd ../Wirehax
mkdir -p firmware
cp ../NumBoot/build/patched_bootloader.bin firmware/bootloader.bin
cd examples/overwrite_bootloader
make clean && make
```

Remettez la calculatrice en mode DFU avec **6 + RESET**, puis :

```bash
sudo make flash
cd ../..

cargo run --release boot
#esayer dans powershell si cela ne fonctionne pas
```

Attendez la fin de la réécriture avant de revenir en mode DFU.

## 6. Compiler et flasher NumBoot

Revenez dans le dossier NumBoot :

```bash
make clean
make MODE=prod
```

Le sélecteur généré est `build/prod_slota/num_boot.bin`.

### Sélecteur et OS du slot A

Revenez en mode DFU avant de poursuivre si la calculatrice a quitté ce mode.

Le slot A nécessite un firmware spécialement compilé ou relocalisé pour sa nouvelle adresse. Il ne suffit pas de renommer ou de déplacer un Epsilon standard.
Une version spécialemment recolaisé de epsilon 24.5 pour le slot a est disponible dans les [Releases](https://github.com/algorythmice/NumBoot/releases)

Flashez le sélecteur, puis le firmware A :

```bash
sudo dfu-util -i 0 -a 0 -s 0x90000000 -D build/prod_slota/num_boot.bin
sudo dfu-util -i 0 -a 0 -s 0x90020000 -D slot-a-modified-epsilon.bin
```

### OS du slot B

Remplacez le nom du fichier par celui de votre firmware compatible :

```bash
sudo dfu-util -i 0 -a 0 -s 0x90400000 -D os_b_au_choix.bin
```

## Option : verifier / flasher par DFU sans Wirehax

Un utilitaire hote est disponible dans `tools/dfu_bootloader.py`. **Il ne modifie pas le firmware NumBoot** et ne cree pas de nouveau peripherique USB DFU. Il fonctionne uniquement si le peripherique expose deja **la Flash interne** a l'adresse `0x08000000` et autorise lecture/ecriture. Un DFU exposant seulement `0x90000000` (QSPI) et `0x24000000` (RAM), comme celui observe sur certaines N0120, **ne peut pas** programmer le bootloader interne avec cet outil. Le script s'arrete sans ecrire.

Diagnostic (aucune ecriture) :

```bash
python3 tools/dfu_bootloader.py
python3 tools/dfu_bootloader.py --image build/patched_bootloader.bin
```

Si le DFU interne existe et que les protections le permettent, sauvegarde automatique puis programmation et relecture (commande volontairement explicite) :

```bash
sha256sum build/patched_bootloader.bin
python3 tools/dfu_bootloader.py --image build/patched_bootloader.bin --write --confirm-sha256 EMPREINTE_SHA256
```

Pour un DFU ROM STM32 declare sous `0483:df11`, ajouter `--device 0483:df11`. Le script exige un binaire de 128 Kio avec des vecteurs plausibles, la confirmation SHA-256 exacte, une sauvegarde DFU complete avant toute ecriture, puis compare la relecture. **Cela ne contourne aucune protection materielle ni logicielle** ; l'ecriture peut etre refusee par la puce. Prevoir une possibilite de recuperation SWD/ST-Link.

## Diagnostic embarque de la Flash interne (lecture seule)

Pour examiner les protections STM32H7 avant toute tentative de recuperation du bootloader, maintenez **Retour/BACK** pendant le demarrage de NumBoot. Un ecran de diagnostic affiche les registres `FLASH_CR`, `FLASH_SR`, `OPTSR_CUR`, `WPSN_CUR` et `BOOT_CUR`. Relachez puis rappuyez sur BACK pour revenir au selecteur. Cette fonction ne debloque pas les protections, ne modifie pas les option bytes et n'ecrit pas dans `0x08000000`.

Le projet `NumCrack/Slothax-N0120/overwrite_bootloader` utilise une approche differente : un programme de slot directement execute qui gere lui-meme la Flash interne, sans necessiter un peripherique USB DFU expose. Son code ajoute aussi une configuration de secours vers la ROM STM32, qui doit etre soigneusement validee pour chaque revision de carte. L'outil DFU sur PC ajoute plus haut ne se substitue pas a cet algorithme embarque.

## 7. Organisation de la mémoire

| Composant | Adresse | Espace maximal |
| --- | --- | ---: |
| Bootloader interne | `0x08000000` | 128 Kio |
| NumBoot | `0x90000000` | 128 Kio |
| OS A décalé | `0x90020000` | 3968 Kio |
| OS B | `0x90400000` | 4 Mio |

## Avertissement et responsabilité

NumBoot est un projet indépendant à vocation éducative, destiné à la recherche sur les systèmes embarqués. Il n'est pas affilié à NumWorks.

Le logiciel est fourni en l'état, sans garantie. Dans les limites prévues par la loi, les auteurs déclinent toute responsabilité en cas de dommage, de blocage de la calculatrice ou de perte de données. Utilisez uniquement votre propre matériel, respectez les licences et les règlements d'examen et ne redistribuez pas de firmware propriétaire sans autorisation.
