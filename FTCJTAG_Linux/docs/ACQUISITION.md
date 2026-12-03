# Acquisition evidence and restrictions

Acquisition date: 2026-12-03. Exact URLs, local filenames, declared versions, file sizes, SHA-256 hashes and archive member lists are recorded in `DEPENDENCIES.json`. Extracted D2XX file hashes are in `docs/d2xx-extracted-hashes.json`. The source archive and D2XX archive were opened as ZIP and gzip/tar respectively, and their actual extracted contents inspected. ZIP CRC checks passed. These hashes identify acquired bytes; FTDI did not provide an independently verified published archive checksum here.

## Sources and selection

Primary FTDI pages consulted:

- https://ftdichip.com/software-examples/mpsse-projects/ftcjtag-examples/
- https://ftdichip.com/drivers/d2xx-drivers/
- https://ftdichip.com/document/application-notes/
- https://ftdichip.com/document/programming-guides/
- https://ftdichip.com/document/installation-guides/

Direct HTTP requests to the primary FTDI domain returned 403 in this environment. Web search could read page text but could not download the archives. FTDI's accessible regional site supplied the original source and selected driver:

- https://www.ftdichip.cn/Support/SoftwareExamples/MPSSE/FTCJTAG.htm lists `FTCJTAG/FTCJTAG_Source.zip` and identifies the FT2232H/FT4232H 2.0.0 release.
- https://www.ftdichip.cn/Drivers/D2XX.htm lists `D2XX/Linux/libftd2xx-linux-x86_64-1.4.33.tgz`.
- https://www.ftdichip.cn/Support/Documents/ProgramGuides.htm lists AN_110 as the FTCJTAG programmer reference.

Saved listing pages are retained in the workspace under `docs/acquisition/`. The selected source is the official archive, not a mirror. It includes the original implementation, high-speed classes, high-speed APIs, Visual Studio project and FTDI license.

The public `abrahanlp/FTCJTAG-by-FP` archive was downloaded while investigating access failures. Its FTDI-derived code and license were inspected. The acquired revision is recorded in `docs/acquisition/mirror-commit.json`. The mirror is not a build input, its ZIP is excluded from deployment, and none of its modifications were selected. The OpenRISC and SourceForge alternatives were unnecessary after obtaining the original source; completion does not depend on SourceForge.

D2XX 1.4.34 evaluation was acquisition-limited: the attempted regional path `https://www.ftdichip.cn/Drivers/D2XX/Linux/libftd2xx-linux-x86_64-1.4.34.tgz` returned 404, and the attempted main-domain upload path returned 403. No 1.4.34 archive or binary is claimed to have been inspected. Version 1.4.33 was selected only after inspecting its own matched headers, release notes, README and ELF requirements. Its README is dated 2025-03-18; its binary requires at most GLIBC_2.17 and loads successfully in Rocky 8.10. Header/library paths remain configurable for the unknown laptop version.

## Reference metadata checked from acquired documents

| Reference | Acquired title and version | Use |
|---|---|---|
| AN_110 | Programmers Guide for High Speed FTCJTAG DLL, 1.2, 2009-03-18 | Public high-speed API, statuses, structures, sizes, parameter meanings and TAP states |
| AN_108 | Command Processor for MPSSE and MCU Host Bus Emulation Modes, 1.5, 2011-09-09 | Commands, edge selection, data order, bit counts, TMS commands, GPIO and clock modes |
| AN_135 | FTDI MPSSE Basics, 1.1, 2010-03-12 | Initialization and MPSSE operation |
| AN_129 | Interfacing FTDI USB Hi-Speed Devices to a JTAG TAP, 1.1, 2011-09-02 | JTAG electrical/interface context |
| AN_220 | FTDI Drivers Installation Guide for Linux, 2.1, 2017-06-07 | Linux D2XX operation context |
| D2XX Guide | D2XX Programmer's Guide, 1.4, 2019-06-24 | D2XX calls and Linux limitations |
| FT2232H datasheet | FT2232H Dual High Speed USB to Multipurpose UART/FIFO IC, 2.9 | MPSSE channel and pin capabilities |
| Original FTCJTAG Guide | Welcome to the FTCJTAG Programmer's Guide, unversioned HTML introduction | Historical context only; not used to override AN_110 |

AN_129's actual title differs from the shortened title in the request. AN_135's acquired PDF says 2010-03-12; a web table's different date is not substituted for the document itself. AN_220's PDF says 2.1 even though some listing text reports 2.0. The AN_110 cover was rendered and visually checked, confirming title, reference FT_000111, version 1.2 and date. PDF text was extracted for technical review; documents are retained unchanged locally.

The original guide introduction was downloaded from `https://www.ftdichip.cn/Support/Knowledgebase/jtagintroduction.htm`. Standalone older guide PDF attempts at `ProgramGuides/FTCJTAG_Programmer%27s_Guide.pdf` and `ProgramGuides/FTCJTAGPG10.pdf` returned 404. Only the acquired HTML introduction is recorded as downloaded; the full high-speed guide is AN_110.

## Build environment

Official root filesystem URL:

https://download.rockylinux.org/pub/rocky/8/images/x86_64/Rocky-8-Container-Base-8.10-20240528.0.x86_64.tar.xz

SHA-256: `2894ffbf4dfceade24ed3378666ee98949f91488d17e9f8f5d1491b2ef931865`

This matches the corresponding `.CHECKSUM` downloaded from the same Rocky directory. The xz/tar image was decompressed and imported into the project-local WSL2 distribution `FTCJTAG-Rocky810`; its storage is under the workspace `.buildenv/rocky`. No pre-existing WSL distribution was available. GCC/G++, GNU Make, binutils, file, Python, Poppler and sanitizer runtimes were installed inside this environment from Rocky repositories. `build/environment.txt` records exact compiler/runtime versions. The root filesystem and toolchain are not deployed.

## Redistribution decisions

- Original FTDI source: the supplied license explicitly permits modification and redistribution with the FTDI copyright notice intact. Original files and notices are preserved, including in the offline archive.
- Port source: original FTDI portions retain that license; no additional restriction is imposed by this port. The source license has no explicit commercial-use exclusion. It is supplied without warranty.
- D2XX: the header permits redistribution with unchanged license information, limits use to FTDI-based products, and includes proprietary-driver terms. The package README also identifies embedded libusb under LGPL. Its advertised libusb source directory is absent from the inspected package. Complete LGPL binary redistribution compliance could not be established from the obtained materials. Therefore the deployment archive excludes D2XX binaries and the downloaded driver archive, and uses the laptop's existing installation. Headers and the complete relevant FTDI notice are retained.
- Reference documents and website snapshots: no redistribution permission was established. They remain as local development references and are omitted from the offline archive. The manifest supplies their exact official acquisition URLs and hashes.
- Rocky rootfs/build tools: development environment only, excluded from deployment.

`scripts/download_dependencies.sh` reproduces the selected downloads with pinned SHA-256 verification and refuses to replace differing local source or driver files. Normal offline builds never invoke it.
