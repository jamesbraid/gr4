# Readings: the shipped GE11 and host-interface program files

Files of the IRIX 6.5.0 base set under `usr/gfx/ucode`. Which board takes which is in
[microcode download](../../../software/kernel/microcode-download.md#which-file-established); the layout is in
[image-container.md](../image-container.md).

| File | What it is and what loads it |
|---|---|
| `usr/gfx/ucode/ge11.bin` | **Established.** The first-generation geometry-engine program, 712704 bytes of 12-byte lines (59392 lines), downloaded by `mgras.a` through the diagnostic ports for a product other than 2 or 3 whose engine revision is below 2 |
| `usr/gfx/ucode/ge11_revB.bin` | **Established.** The geometry-engine program for engine revision 2 or more on a product other than 2 or 3, the same 712704-byte layout, taken instead of `ge11.bin` by `gfxinit` |
| `usr/gfx/ucode/ge11_revB_HQ4.bin` | **Established.** The geometry-engine program for product 2 or 3, which is every captured Octane and Origin board; 712704 bytes, paired with `hq3_revB_HQ4.bin` |
| `usr/gfx/ucode/hq3.bin` | **Established.** The first-generation host-interface program, 20480 bytes, loaded with `ge11.bin`; its handler slots send the engine addresses of that image, so the two must be kept as a pair |
| `usr/gfx/ucode/MGRAS/hq3_revB_HQ4.u` | **Established.** Listing of the HQ4 host-interface program, 59394 bytes, naming the module of each word; `gfxinit` reads it beside the `.bin` to build the 12 configuration words it passes to the kernel |
| `usr/gfx/ucode/MG/mgras_ge_revB_HQ4.u` | **Established.** Listing of the HQ4 geometry-engine program, 2148384 bytes, with the module name of each instruction line; the source of the engine module names used on the token page (0x6e19 is in `sync`) |
| `usr/gfx/ucode/MG/mgras_ge.hex` | **Established.** Text form of the first-generation program, 1365875 bytes: one line per word index with 72 bits as 18 hex digits (index 0002 is `77f9c007c88cf80000`); no held loader reads it |
| `usr/gfx/ucode/MG/mgras_geif.u` | **Inferred.** A 2048-byte table holding 90 nonzero engine addresses, nine of which are also targets of host-interface `op5a` words; no shipped file loads it and its reader is unknown, which a shipped reader or the assembler's documentation would settle |
| `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` | **Established.** The geometry-engine state dump program that `gfxinit` runs before loading the `_DB` images when `impact_trace` is on; it claims the board with ioctl 0x6d670007 (0x4091b0) and releases it at 0x409114 |
