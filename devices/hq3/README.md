# hq3

Command Engine, Host Bus Interface, FIFO Controller, and Graphics TLB for SGI Impact (GR4).

Host interface and command processor registers of the Impact graphics subsystem.

Source: driver and diagnostic readings.

Also searched as: HQ3, HQ4, hq3.bin, `hq3_revB.bin`, `hq3_revB_HQ4.bin`, `hq3_revB_HQ4.u`, host interface ASIC, command engine, bus interface ASIC, FIFO controller, graphics TLB, `srv_hq4_dma`, `mgras_hq4_lowater_intr`, GIO64 host interface, XIO host interface, microcode sequencer.

[HQ3.h](HQ3.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [HQ context image: bank words and flags](context-image.md)
- [HQ3 and HQ4 byte order for a little-endian host](byte-order.md)
- [MGRAS microcode download](../../software/kernel/microcode-download.md) (the host-interface and geometry-engine load, on both groups)
- [IMPACT microcode files: names, hashes, formats and the load sequence](../../software/ucode/microcode-files.md) (file layouts and a step table with the address of each store)
- [GE11 geometry tokens: the path from the host to the geometry engine](../ge11/geometry-tokens.md) (how the host-interface program dispatches a command)
- [HQ token routing](token-routing.md) (what the program does with each token 0x00 to 0x100, with [the table](token-routing.tsv))

## Used by

- [MGRAS display timing](../../software/kernel/display-timing.md)
- [MGRAS HQ4 host interface](../../software/kernel/hq4-host-interface.md)
- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)
- [MGRAS client selection and feedback](../../software/opengl/client-selection-feedback.md)
- [MGRAS GL command stream](../../software/opengl/gl-commands.md)
- [MGRAS pixel texture state](../../software/opengl/pixel-texture.md)

## Video DMA wait in the Octane digital video driver

The video option's CSC table load, the other waits it makes and the video registers are on [the video option page](../video-option/README.md).

Read by disassembly from `srv_hq4_dma.o` in the 6.5.30 `srv.a` (sha256 `829bae1f9d5c57535068db5196960c641387792439cdfea764f9f2854d6f59fe`); every statement is inferred from shipped software unless marked.

- The wait polls a 32-bit word at the board base plus `0x20000`, the HQ status word (`HQ_GL_STATUS_OFFSET`), and tests bit 12 (`HQ_GL_STATUS_DMA_BUSY`). Bit set means busy, clear means done. The offset and width are read straight from the instructions; the register is the one the hq3 `status` register describes, which has no other bit 12 reader.
- It polls up to 200 times. On board revision 1 it writes `0x55` to the word at `base + 0x70808` and sleeps 500 microseconds at intervals; on other revisions it waits a short nanosecond delay each pass. On timeout it stores 2 to `base + 0x81010` (abort) and logs.
- `srv_hq4_setup_vdma` does not touch the board: it builds the digital video driver's own page list (a table of 16-byte entries from `kvtophys`; not the graphics DMA translation table, whose entries are 4 bytes on an Octane and 8 on an Origin, one per 4 KiB page, [hq4-image-write.md](../../software/kernel/hq4-image-write.md)) under a lock. The board writes are in `srv_hq4_vdma`, in this order: `0x2000000` to `base + 0x11028` (interrupt pending clear), a caller-built word to `base + 0x60018`, a mode word to `base + 0x81018`, a 64-bit descriptor to `base + 0x81000`, then bits 0 and 4 to `base + 0x81010`, which starts the transfer, and the wait follows.
- The graphics kernel driver does not read this bit alone. Its DMA read wait (`WAIT_FOR_READDMA` in `mgras_tex_io.o`, 6.5 base build) polls `base + 0x20200` masked with `0x1eff`, which includes bit 12 of that word (`address_gen_dma` in `dma_busy`). So the kernel gives only a weak second reading that bit 12 relates to DMA; it does not confirm the `0x20000` word. What sets and clears bit 12 of the status word is **unknown**.

## Offset group of the Indigo2 board (HQ3 on GIO64)

The Indigo2 IMPACT board decodes the group below, relative to the board base (`0x1f000000`, the graphics slot; `0x1f400000` for a second board, see [the second-board page](../mgras/indigo2-second-board.md); both bases are in the IP22 and IP28 kernel objects' board table). The names and offsets are the comments of the `mgras_hw` structure in the IRIX 6.5.7 standalone graphics diagnostic's hardware-structure header; the last column says whether the 6.5.0 Indigo2 kernel object (`usr/cpu/sysgen/IP28boot/mgras.o`, `mgras_init.o`) uses the same offset. **Established** where the object agrees, otherwise a software expectation from the header. The XIO boards (Octane, Origin) use a different group: the `0x011000` interrupt block, `0x020000` status, `0x058000` diagnostic ports and the `0x120400` command window ([HQ4 host interface](../../software/kernel/hq4-host-interface.md)).

| Offset | Name in the header | In the kernel object |
|---|---|---|
| `0x040000` to `0x045ffc` | microcode RAM (6,144 words) | yes: download stores |
| `0x046000` | microcode program counter | read only, in a debug dump |
| `0x050000` | `hq_config` | yes: `MgrasStart` writes `0x7e8c` or a derived value; the geometry-engine download saves, sets bit 3 and restores it |
| `0x050004`, `0x050008`, `0x05000c` | `flag_ctx`, `flag_set_priv`, `flag_clr_priv` | `0x050008` yes: download tests `0x40000` |
| `0x050010` to `0x05001c` | flag enable set and clear, interrupt enable set and clear | `0x050018` yes: `MgrasInitialize` writes `0x4400e200` |
| `0x050020` to `0x050034` | command and data FIFO marks and delays | header only |
| `0x050040`, `0x050044`, `0x050048`, `0x05004c` | geometry engine 0 and 1 diagnostic data and address ports | yes |
| `0x050050`, `0x050080`, `0x050100` | context switch, privileged command FIFO (64-bit), context data | `0x050050` yes: one store in the kernel's context switch (established); `0x050080` yes: the 6.5.22 IP28 DMA object stores doublewords at board base plus `0x050080` (`MgrasInitDMA`, `MgrasResetTxTbl_Kern`, `mgrasTeardown`, `mgrasDmaUtil`, `MgrasDmaEditAppend`), each ahead of a poll of the FIFO status word at `0x070004` (established as the stores; that the port is the privileged command FIFO is inferred from the header's name and the poll) |
| `0x050108` to `0x050114` | buffer FIFO marks and delay, `gio_config` | `0x050114` yes |
| `0x050200` to `0x0502ff` | raster-interface context RAM; words at `+0x22c`, `+0x230` are the diagnostic read words | yes |
| `0x050300`, `0x050500` | host address generator and host interface context RAM | header only |
| `0x060000` to `0x06ffff` | display-bus device windows; the board configuration word is at `0x062408` | yes |
| `0x070008`, `0x07000c` | `flag_set`, `flag_clr` (user) | yes: the 6.5.22 IP28 objects store to `0x070008` (`MgrasStart` writes `0x10000`, `MgrasValidateClip`) and to `0x07000c` (`MgrasPcxSwap` writes `0x100000`, `MgrasRestoreTexData`, `__Mgr_ReturnMode`), and read `0x070008` in several routines (established as the accesses; the set and clear roles are inferred from the header's names and the paired use) |
| `0x070100`, `0x070104` | `gio_status`, `busy_dma` | `0x070104` yes: bit 0 is the download's wait |
| `0x07c000` | raster register window | header only |
| `0x080000` | command FIFO window | header only |

[HQ3.h](HQ3.h) carries the same map with more names. A per-register reset value and the field layouts are not known for this group either.

The diagnostic header's own comments put the privileged command FIFO at `0x0500f0` and the context switch at `0x0500f8` (the context data word at `0x050100` agrees). That placement is superseded: the kernel's context-switch store is at `0x050050` (established) and [HQ3.h](HQ3.h) puts the privileged port at `0x050080` (inferred), and its note calls the earlier placement unevidenced. A model uses `0x050050` and `0x050080`.

On an XIO board the same roles sit at other offsets, graded in [the Indigo2 group against the Octane group](../../software/kernel/interrupts-and-hq3-group.md#the-indigo2-hq3-group-against-the-octane-hq4-group): the interrupt enable word `0x050018` pairs with `0x011040` (established as role), the privileged command port `0x050080` with `0x130400` (inferred), the user flag set `0x070008` with `0x020010` (inferred) and the user command port `0x070080` with `0x020400` (inferred); the user flag clear `0x07000c` has no counterpart found. The HQ3 offsets themselves are not decoded as those ports on an XIO board.

This group is the Indigo2 board's (GIO64). An XIO board (Octane, Origin) decodes the HQ4 group instead, at `0x011000`, `0x020000`, `0x040000` and `0x130400`, with the HQ microcode RAM at `0x050000` and the display-bus device windows at `0x060000` to `0x07ffff`; the two groups are paired register by register in [the Indigo2 group against the Octane group](../../software/kernel/interrupts-and-hq3-group.md#the-indigo2-hq3-group-against-the-octane-hq4-group) (established for the kernel's accesses; the pairing of the user flag, user status and bus status words is inferred). So a board model on XIO answers `0x050018`, `0x070008` and `0x070080` as the microcode RAM and device windows, not as the HQ3 flag, interrupt-enable and command ports; an engine written to the HQ3 numbering must be fed through the HQ4 offsets above, with the HQ3 offsets as its internal addresses only.

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers), whose offsets are register indexes (Indigo2 byte offset = `0x40000 + 4 * index`), with the commented layout in [HQ3.h](HQ3.h); the Octane window map is in [HQ4 host interface](../../software/kernel/hq4-host-interface.md#interrupt-block) |
| reset values | Unknown: no register has a measured hardware reset value; only the start-up values the drivers write are known ([reset values](token-routing.md#reset-values)); would be settled by a read of the host-interface registers on a board before any driver has run |
| bring-up sequence | [Reset and configuration words (Indigo2)](../../software/kernel/indigo2-host-startup.md#reset-and-configuration-words) and [the loader's order (both boards)](../../software/kernel/microcode-download.md#the-loaders-order) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources) and [the retrace interrupt](../../software/kernel/hq4-host-interface.md#retrace-interrupt) |
| DMA and descriptor formats | [Octane page list](../../software/kernel/hq4-host-interface.md#octane-page-list) and [host transfer table entries and request lists](../../software/kernel/host-transfer-tables.md#table-entries-and-request-lists) |
| byte order | [HQ3 and HQ4 byte order for a little-endian host](byte-order.md#short-answer) |
| error behaviour | [A command cut short](../../software/kernel/hq4-host-interface.md#a-command-cut-short) and [taking the board back after a crash](../../software/kernel/hq4-host-interface.md#taking-the-board-back-after-a-crash-or-a-lost-manager) |
| timing and ordering | [Status bits and waits](../../software/kernel/hq4-host-interface.md#status-bits-and-waits) and [FIFO thresholds](../../software/kernel/hq4-host-interface.md#fifo-thresholds) |
| revision differences | [Board revision (Indigo2)](../../software/kernel/indigo2-host-startup.md#board-revision) and [the Indigo2 group against the Octane group](../../software/kernel/interrupts-and-hq3-group.md#the-indigo2-hq3-group-against-the-octane-hq4-group) |
| software expectations | [What each token class means](token-routing.md#what-each-class-means), [where the shipped code writes commands](token-routing.md#where-the-shipped-code-writes-commands-0x124400-0x120400-and-0x020400) and [the context image's bank words](context-image.md) |
| pixel formats and arithmetic | [The formatter's vertex-data conversion](byte-order.md#formatter); the OCTANE Technical Report (section 4.2.1) says HQ4 converts OpenGL pixel types to the board's formats, and the conversion routines run in the geometry engine ([pixel program routines](../ge11/pixel-program-and-state-words.md#pixel-program-routines)); the stored layouts are in [RE4 pixel storage](../re4/raster-state.md#pixel-storage) |
| algorithms | [How the token table is made](token-routing.md#how-the-table-is-made); the rule HQ4 uses to share work between two engines is Unknown (published only as "load balancing by command FIFO fill", [conflicts table](../ge11/image-container.md#conflicts-with-the-older-reading-in-ge11h)); would be settled by a bus trace of a two-engine board or a read of the host-interface program's dispatch code |
| errata and driver workarounds | One, from the IRIX 6.5.7 standalone diagnostic (software expectation: no release note or errata sheet is held). Its host-interface TLB test checks the valid-bit word and then stops: the part that writes TLB entries and reads their tag and physical-address fields back through the TLB test register (selected by bit 14 of the GIO configuration word) is compiled out behind a switch named for the HQ4 diagnostic TLB read bug being fixed. So reading TLB entries back that way is expected not to work on HQ4 hardware (the TLB registers are in the [register reference](registers.md#registers)); the kernel's wait and watchdog loops are in the timing row. Searched the OCTANE Technical Report (section 4.2), the Octane IDE Reference Guide (chapters 7, 8, appendix A) and the diagnostic's design notes; no other erratum, and no IRIX graphics release notes are held in the Library (what would settle more: an errata sheet or the release notes for the graphics software). |
| board wiring | [Offset group of the Indigo2 board (HQ3 on GIO64)](#offset-group-of-the-indigo2-board-hq3-on-gio64) and [where the Octane board's interrupt packets go](../../software/kernel/hq4-host-interface.md#where-the-boards-interrupt-packets-go) |

Checklist: complete
