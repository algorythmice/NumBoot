# Legal — NumBoot

## 1. Independence and trademarks

NumBoot is an independent project for the NumWorks N0120 calculator. It is not affiliated with, sponsored by, endorsed by, or supported by NumWorks SAS.

The names NumWorks and Epsilon, and any associated trademarks and logos, belong to their respective owners. They are referenced solely to identify compatible hardware and software. Their use does not imply any official relationship.

## 2. Purpose of the project

NumBoot is an experimental dual-boot selector developed for educational purposes, embedded systems research, firmware interoperability, and the exploration of alternative operating systems on compatible hardware.

The project is intended for experimentation on devices that users own or are authorized to modify. It is not intended to facilitate cheating, unauthorized access to devices, or infringement of third-party rights.

Certain interoperability and reverse-engineering activities may be permitted under applicable law, subject to specific conditions. Relevant provisions include Article 6 of [Directive 2009/24/EC](https://eur-lex.europa.eu/legal-content/EN/TXT/?uri=CELEX%3A32009L0024) and Article L. 122-6-1 of the [French Intellectual Property Code](https://www.legifrance.gouv.fr/codes/article_lc/LEGIARTI000044365559).

These provisions do not constitute a general authorization to circumvent protection measures, modify software, or redistribute proprietary firmware. Users must assess the rules applicable to their circumstances and jurisdiction.

## 3. Firmware and third-party intellectual property

NumBoot's own source code is separate from the original firmware and bootloader supplied with NumWorks calculators.

Original NumWorks firmware, modified versions of Epsilon, bootloader images, and other third-party material remain subject to their respective licenses and intellectual property rights. Modifying a binary does not transfer ownership of its underlying code or automatically grant the right to redistribute it.

Any third-party material distributed through this repository, its Releases, or elsewhere must have an applicable license, permission, or other valid legal basis. Users should keep personal firmware backups private unless redistribution is expressly permitted.

No rights to third-party intellectual property are granted by this document.

## 4. WireHax and software licensing

NumBoot relies on [WireHax](https://github.com/NumCrack/Wirehax), an independent project distributed under the GNU General Public License, version 3 or later (GPL-3.0-or-later).

Credit goes to the WireHax authors and contributors for their research and development. NumBoot includes a compatibility modification of WireHax in `fix_wirehax/v20_24.rs`.

WireHax-derived code remains subject to its upstream license. Redistribution must preserve the applicable copyright and license notices, identify modifications as required, and comply with the corresponding source-code obligations wherever applicable.

See the [WireHax repository](https://github.com/NumCrack/Wirehax) and the [GNU GPL v3](https://www.gnu.org/licenses/gpl-3.0.html) for the relevant terms.

This legal notice is not a software license and does not replace the applicable license of NumBoot or any third-party component. Nothing in this notice is intended to restrict rights granted by an applicable open-source license.

## 5. Examinations and academic integrity

NumBoot is not designed or intended for academic dishonesty.

Replacing or modifying a calculator's bootloader or operating system may invalidate its examination compliance. The presence of an exam-mode indicator, including an LED, is not proof that a modified device meets examination requirements.

Users are responsible for checking the rules of their school, examination authority or other relevant institution. This includes, where applicable, the French examination requirements described in [Circular No. 2015-178](https://www.education.gouv.fr/sites/default/files/document/BO_MESR_42_12-11-2015_496849.pdf-232611.pdf).

Do not use a modified calculator in an examination unless the applicable rules expressly permit it. Use an approved, unmodified calculator when required.

## 6. Risks and warranty

> [!CAUTION]
> NumBoot modifies the calculator's bootloader and firmware storage. Incorrect images, incompatible hardware or firmware, programming errors, or interrupted operations can cause permanent damage or render the device unusable.

Potential consequences include:

- Loss or corruption of data, settings, and installed firmware.
- Boot failures, device lockout, or permanent bricking.
- Loss of normal updates, recovery functionality, or technical support.
- Possible effects on warranty coverage, subject to applicable law.
- The need for external recovery equipment or hardware repair.

Before installing NumBoot, users should make and securely retain verified backups, check hardware and firmware compatibility, and prepare an appropriate recovery method. Backups do not guarantee that recovery will be possible.

The software and accompanying documentation are supplied as-is, without guarantees of compatibility, reliability, fitness for a particular purpose, or successful recovery.

## 7. Limitation of liability

To the maximum extent permitted by applicable law, the NumBoot authors, maintainers and contributors disclaim liability for losses or damages arising from the use, misuse, modification or inability to use the project, including damage to hardware, loss of data and examination-related consequences.

Nothing in this notice excludes or limits any liability or mandatory rights that cannot lawfully be excluded or limited. Applicable software licenses remain controlling for the components they cover.

This document describes the project's intended use and general legal considerations. It does not constitute legal advice.

## 8. Reporting intellectual property concerns

If you believe that material distributed with NumBoot infringes your rights, please notify the maintainers through the [NumBoot repository](https://github.com/algorythmice/NumBoot/issues), identifying the affected file or Release and the reason for your concern. Do not publish confidential information or proprietary firmware in public issue reports.
