# DAC and XMAP behaviour

The TrueColor DAC (display-bus device 6) and the XMAP window router inside each pixel processor (device 7) share the colour map's bus window layout. This page covers how software drives them and what it checks. Port lists are in [CMAP.h](CMAP.h); the colour map chips are on [CMAP colour map behaviour](behaviour.md). The write-by-write start-up order is in [default video bring-up](../../software/kernel/default-video-bringup.md).

## Sources and grades

- The IRIX 6.5.7 standalone diagnostic (DAC and XMAP tests) and the PROM graphics library's board initialisation, read as source; the 6.5.22 and 6.5.30 kernel objects through the bring-up page.
- The Analog Devices ADV7160/ADV7162 data sheet (Rev. 0, 1995) for the DAC's own register names. No chip manual is held for the XMAP, which sits inside the pixel processor.
- Established means a store, load, constant or comment in that source, that is, what the software does. What that says about the chip is a software expectation: no manual (other than the ADV7160/ADV7162 data sheet for the DAC) is held and nothing was measured.

## DAC access and identity

- **Ports.** Address, palette data, command data and mode, at register select 0 to 3 of the device window. On Octane the stores go to `0x071810` (address, halfword), `0x071890` (palette, halfword per colour), `0x071910` (command data, byte) and `0x071988` (mode, byte). Established for the stores. The offset within the window is the register select times `0x80` plus the access-width code times 8, so the select steps are `0x80` apart: the first three ports use the 16-bit width code (`0x10`, giving offsets `0x10`, `0x90`, `0x110` in the device 6 window, which starts at `0x071800` on Octane) and the mode port uses the 8-bit code (`0x08`, giving `0x188`), which is why `0x071988` and not `0x071990`. Established from the diagnostic's port definitions and the kernel's stores.
- **Register number.** Small numbers are written as a byte to `0x071811`; numbers above 255 and the usual writes go as a halfword with the two bytes swapped (register `0x204` is the halfword `0x0402`). The diagnostic's helpers swap the halfword back on a read. Which byte lane a byte access uses was not derived. Established for the stores.
- **Identity.** Register 3 reads `0x79` on an ADV7162 (the check requires it) or `0x76` on the older part, which the diagnostic accepts with a warning. Register `0x0b` is the revision: 1 on the newer part and 0 on the older. The data sheet gives `0x79` to the ADV7162 and `0x76` to the ADV7160. Established for the diagnostic's checks; the ID values and which part each belongs to are in the data sheet section above. **Which part the board carries:** the ADV7162, **inferred** from the ID the kernel and PROM require (0x79, a value the data sheet gives to that part alone). No part marking or board photograph is held, and no source documents an ADV7161, a name earlier headers used and now dropped. Whether a shipped board returns 0x76 (the ADV7160), as the diagnostic's warning path allows, is unknown. A part marking on a board, or an ID read from one, would settle both.
- **Mode port.** The reset pulse is three writes of 3, 2, 3 (bit 0 is the reset line, low during the middle write); the same three writes begin the kernel's and the library's DAC start-up. The diagnostic's comment says the DAC powers up in the earlier 7150 compatibility mode, so the first byte-form write (register 5, value `0x89`) enables the upper address byte; the mode port's other bits are not named. Established as writes and a comment; the data sheet section above confirms the power-up compatibility mode.

## DAC power-on state and palette access (data sheet)

The ADV7160/ADV7162 data sheet (Analog Devices, REV. 0, 1995; SHA-256 `c8fa1a6dfc222d72655b9a33298198eae8675add875e96690e719b0dec713c24`, from the public Analog Devices release) states the part's own behaviour. These are established for the part. That the board's DAC is that part rests on the ID register check above.

- **Power-on reset** (page 24). The part resets itself when its supply rises, for 1 microsecond, and must not be accessed meanwhile. Afterwards the mode register and command registers 2 and 3 have every bit set, and command registers 1, 4 and 5 and the address register read zero. The MPU port comes up 10 bits wide, and the pixel sequence starts at pixel A.
- **Compatibility.** Command register 1 bit 3 clear makes the part compatible with the ADV7150, so the upper address byte is reachable only after software sets it. This is why the diagnostic's first byte-form write sets it (page 27, command register 1 description).
- **Palette access** (page 24). Three successive accesses give red, green, then blue, and the address register then steps on by itself. The colour pointer returns to red after a blue access or on any write of the address register. After the last main entry (`0xff`) the address wraps to 0. The three overlay colours live at addresses `0x101` to `0x103`, reached by writing `0x101` to the address register first. Control register accesses at `0x200` to `0x204` and cursor image accesses also step the address.
- **ID and revision** (pages 27 and 30). The ID register (address 3) is read-only and always returns `0x76` for the ADV7160 and `0x79` for the ADV7162. The revision register (address `0x0b`) is read-only and holds the silicon revision. The data sheet does not say which revision value belongs to which release, so the diagnostic's "1 on the newer part, 0 on the older" stays a software expectation.

## DAC start-up values

After the reset pulse and the unlock write, the kernel writes: register `0x0d` (command 5) `0x40` (the diagnostic's comment says it must be on for the PLL to run), pixel mask `0xff`, command 1 `0x89`, command 2 `0xec`, command 3 `0xc0` (4:1 pixel multiplexing), command 4 `0x06`, cursor control `0x01` (cursor off). The diagnostic writes the same except command 2, which is `0xe4`; the PROM library's constants are not held. The diagnostic reads each of those back and fails on a mismatch. Established as writes; the bit names come from the data sheet and are inferred for each value.

The PLL registers `0x0c` (reference divide), `0x0f` (feedback divide) and `0x09` (control) are written per timing; the arithmetic is on [display timing](../../software/kernel/display-timing.md#clocks).

## Gamma table

The table holds 256 entries of three 10-bit values and is loaded after start-up: address 0, then three halfword writes per entry (red, green, blue). Each value is written as its top eight bits in bits 15:8 and its low two bits in bits 1:0 (`((v & 0x3fc) << 6) | (v & 3)`). The boot ramp is `4 * i + 2` for every channel. Established for the stores; the same table is the DAC's palette RAM in the data sheet, so every pixel, colour-index or direct, passes through it (software expectation, [colour chain](../mgras/visual-buffers.md#colour-chain-depth-colour-map-gamma-and-dac-mgras--impact-octane-and-indigo2)). The data sheet's initialisation example loads the palette RAM with a linear ramp and states no power-on contents for it (established for the part: the sheet's power-on reset covers the mode, command and address registers only). So the board's power-on gamma is unknown, and the first load is the kernel's boot ramp above. A model needs no particular default. What would settle the real contents: a read of the palette before the PROM or kernel writes it.

The diagnostic checks it with an address-uniqueness test (low eight bits, then bits 9:8), a walking-bit test and a pattern test, each comparing 10 bits.

On HQ4 boards the diagnostic can load the table through the host interface's display-bus DMA: a control word for device 6 with select 1. The word layout is inferred.

## Blanking

The X server and kernel blank by writing the pixel mask: register 4, byte `0x04` to `0x071811`, then `0x00` to blank or `0xff` to unblank at `0x071910`. The server's ioctl for it is `0x6d670028`, and the IP30 kernel also stores 1 or 3 to `0x070d88` and drives the flat-panel on/off routines. Established for the stores (the IP28 kernel and IP30 PROM do the same, PROM `0x411a0` to `0x411c8`). The data sheet says the mask is ANDed with each pixel's red, green and blue input, so 0 forces black (software and data sheet agree). The upper byte of the server's 16-bit store has no documented meaning and no visible effect.

## XMAP access

The XMAP lives in each pixel processor at device 7 (control word `0x318c`), so a board has two or four of them. Which ones a write reaches is chosen by the PP1 select register; see [selecting a pixel processor](../mgras/two-re.md#selecting-a-pixel-processor). The window offsets on Octane are `0x071c08` (select, CRS 0), `0x071c88` (index byte, CRS 1), `0x071d00` (config, CRS 2), `0x071d80` (buffer select, CRS 3), `0x071e00` (main mode file, CRS 4), `0x071e80` (overlay mode file, CRS 5), `0x071f00` (DIB, CRS 6) and `0x071f80` (RE-PP control and data, CRS 7).

What the diagnostic found readable or not, from its register table:

| Register | Access | Width tested |
|---|---|---|
| PP1 select, index, config, DIB pointer, top-of-scan, skip and controls 0 to 3, RE-PP control | write only | n/a |
| revision (index byte 4), FIFO capacity (index byte 8) | read only | n/a |
| main buffer select | read and write | 32 bits |
| overlay buffer select | read and write | 8 bits |
| main mode file, 32 entries | read and write | 23 bits |
| overlay mode file, 8 entries | read and write | 10 bits |
| RE-PP data | read and write | n/a |

Established for the diagnostic's own table and masks. The masks are what it compares, so bits above them may exist and be unreadable.

## Configuration and auto-increment

The config word is written through CRS 2 with the index set to 0. Bit 19 is auto-increment of the index after each access, and bit 22 is the FIFO bypass. With auto-increment off, software writes one byte at index 1, which is bits 23:16 of the word: `0x48` sets bypass and auto-increment, `0x08` auto-increment alone, `0x00` clears it. It then writes the full word at index 0. The kernel's word is `0x8073f | ((engines - 1) & 3) << 20` (with bit 22 added while the bypass is on, see [two-engine boards](../mgras/two-re.md#selecting-a-pixel-processor)). The header's field names, 9:0 cursor plane mask and 18:11 constant alpha, are inferred. Established as stores; the effect names are the library's comments.

Bring-up: select every pixel processor, write byte `0x48` to index 1, set the retry time and RE-PP control, write the full config with the bypass bit, set both buffer selects, write every main mode to 12-bit RGB and disable every overlay mode, then write the config again without the bypass bit. The X server and kernel then set the timing words ([default video bring-up](../../software/kernel/default-video-bringup.md#3-mgrasinitrasterbackend-0x15a4-and-0x14a8-ip27-offsets) step 14) and per-window modes later.

## Buffer select and window modes

- **Main buffer select** is one 32-bit word with a bit per main window ID; a set bit shows the window's second buffer. Overlay buffer select is the same for the eight overlay IDs and sits at index byte 4 of the same port (the main one at index byte 0). The kernel and X server rewrite them at retrace; the diagnostic does the same after waiting for line 0. The mapping of a set bit to a particular page is unknown for every visual ([scanout bits](../mgras/two-re.md#scanout-and-window-select-bits)). The kernel's first write after the bypass is the default word, whose numeric value is not held.
- **Main mode** word fields, as the X server programs them: bits 4:0 a format, bits 9:5 a colour map block, bits 12:10 flags, bit 30 handled by software. The rules and the 6.5.22 trace are in [CMAP.h](CMAP.h); the open bits are [main mode words and the colour map groups](dac-and-xmap.md#main-mode-words-and-the-colour-map-groups).
- **Overlay mode** words: bit 0 enable, bits 7:3 colour map block, bits 9:8 not seen. The server writes `0xc1`, `0xc9`, `0xd1`, `0xd9`, `0x1f1`, `0x1f9` for overlay IDs 0 to 5. Inferred: the bits are read from the stores and the disable constant.

## Main mode words and the colour map groups

How the X server builds a main mode word.

The rule, checked by disassembly (held display-server object `usr/lib/X11/dyDDX/impactpc.so`, sha256 `e501c75dc120...`, `mgrasValidateMode` at 0x5e4a4860, read with `retools/tools/hostfacts.py` and a plain disassembly). The routine sets bit 10 (bit 8 for DIDs 32 and up) unless the word at offset 4 of the visual's 20-byte record equals 7, where it clears it (xor with 7 at 0x5e4a4a34, conditional move at 0x5e4a4a4c), and the block replaces bits 9:5 (bits 7:3 for DIDs 32 and up). Bits 11 and 12 are not always clear. When bit 3 of a halfword in the DID's 36-byte record is set (0x5e4a49a8, 0x5e4a49c0), the routine takes bits 21:10 and 4:0 of the word from the record's word at +0xC (masks 0x3FFC1F at 0x5e4a49e0), so bits 11 and 12 can come from there; for DIDs 32 and up it takes bits 8 and 2:0 (mask 0x107 at 0x5e4a4b04). The routine also sets bit 30 when request flags 2 and 4 are both set and clears it when only 2 is (0x5e4a49f4 to 0x5e4a4a18). The record's word is saved from an earlier window on that ID or from a reserved word, described below.

The colour-map group table in the X server module `impactsr.so` (SHA-256 prefix `726dc1e25b71`, table at `0x5c23a8`, twelve 32-byte records) gives display IDs 0 to 7 one 256-entry map each, starting at CMAP entry `0x1000` and running up. Display ID 8 gets one 4,096-entry map at entry 0. Display IDs 9 to 13 get none. Overlay IDs `0x20` to `0x23` get 256-entry maps from `0x1800` up, overlay IDs `0x24` and `0x25` from `0x1e00`, and display ID 14 gets a second 4,096-entry group at entry 0. The table is **established** as the binary's content. The held `impactpc.so` carries the same table as the symbol `mgrasCmapgroupDescr` (`0x5e50bc70`, twelve 32-byte records of: number of display IDs, first display ID, base entry, entries per map, and four more words that look like pointers), read in full, with the same bases and sizes. Shifting a map's base right by 8 gives its map number. The validation routine places that number in mode bits 9:5 for a main ID and bits 7:3 for an overlay ID. With these bases that yields the modes `0x601 + 0x20 * ID` for IDs 0 to 7 and `0x403` for ID 8. The shifts are **established** as the routine's words. That each record's base belongs to its group is **inferred**.

The records are filled by the resource-manager code in the same object. The routine's third argument is the screen's resource-manager structure, holding one 36-byte record per display ID from offset `0x98`: the request flags at offset 8, the mode word at `0xc`, a flag halfword at `0x10`. `SetDIDMode` (`impactpc.so` 0x5e3921f8) calls `mgrasValidateMode` through slot `0x28` of the table `mgrasRRMPriv`, unless flag bit 3 is set and the record already matches the window. It then sets bit 3 and copies the window's request flags (window record offset `0x20`) and mode word (`0x24`, as the routine just rewrote it) into the record (0x5e3922e4 to 0x5e3922fc). `SetReservedID` (0x5e393c24) also loads them, from the record's own words at `0x18` and `0x1c` (0x5e393e40 to 0x5e393e4c). The saved word is taken before the bit 10 and bit 30 rules. So a main ID with bit 3 set keeps its saved format and bits 21:11; a later window still supplies the colour map block and bits 31:22, and the bit 10 and bit 30 rules run again. `SetReservedID` clears bit 3 of the old record when it moves a window off an ID (0x5e393d68). `mgrasInitDIDState` (0x5e3d5e28) starts main records with a zero mode word and overlay records with request flags `0x3c00`. Established by disassembly.

A window's mode word arrives as an argument of the resource manager's calls: `rrmBindRNToClip` stores it at offset `0x24` (0x5e38dc74), and so does the routine in slot 11 (offset `0x2c`) of `rrmFunctionTable` (0x5e390f38; store at 0x5e390fb8, keeping the old bits 14:13).

### Where a client's own mode word comes in

A process with a rendering node can hand the server a mode word of its own. The path:

1. The process issues the rendering-manager ioctl 1008 (`RRM_SETDISPLAYMODE`) with node, hardware mode word and hardware-independent mode, and the kernel's handler (below) passes them to the server as message 11.
2. The server's `rrmEvent` (`usr/gfx/arch/GENERIC/Xsgi`, sha256 prefix `d407a52144d9`, 0x101e9ff0) calls the screen's function slot numbered by the message with the drawable, the OpenGL bit and the two words.
3. Slot 11 is 0x5e390f38 above, which keeps the hardware word as the window's mode word and calls `SetDIDMode`.

- `RRM_SetDisplayMode`, at 0x2e20.
  Sends message 11 (139 for a node with flag 8) holding the window's clip ID, then the independent mode, then the
  hardware word, and invalidates the window's resources; a node with no window fails with error 14, established by disassembly of the IP28 6.5.22 rendering manager.

Established for the stores and calls; that the screen's slot array is `rrmFunctionTable` is inferred from the slot numbering. None of the held GL libraries (OpenGL, IRIS GL and the font library) loads 1008 as a request number, so the shipped OpenGL and IRIS GL do not build their own word; the server picks it from the window's visual and the reserved table below. Inferred from a search for the immediate, which finds the other requests `libGL.so` issues (1000 to 1003, 1006, 1022 to 1024).

### Where bits 11 and 12 come from

The server presets them. `vc3Init` (`impactpc.so` 0x5e366e20; loop from 0x5e3670e0) walks a static table at `0x5e5085c8` of 23 twelve-byte records, each a display ID, its request flags and a mode word. For each one it sends ID and word to the kernel (ioctl `0x6d670001`) and calls `rrmSetReservedDID` with all three; that these land in the record words `SetReservedID` reads is inferred (`mgrasValidateReservedMode`, 0x5e4a4774, passes the record's words at `0x18` and `0x1c` to the same call). Established as the table and the calls.

| Display ID | Flags | Mode word | Bits 12:11 |
|---|---|---|---|
| 0 to 7 | 0 | `0x601 + 0x20 * ID` | neither |
| 8 | 0 | `0x403` | neither |
| 9, 13 | 1 | `0x7a4` | neither |
| 10, 11 | 3 | `0x7a5`, `0x7a7` | neither |
| 12 | 1 | `0x17a8` | bit 12 |
| 14, 15, 16 | 0, 3, 3 | `0xc13`, `0xfb5`, `0xfb7` | bit 11 |
| `0x20` to `0x25` | `0x3c00` | `0xc1`, `0xc9`, `0xd1`, `0xd9`, `0x1f1`, `0x1f9` | overlay words |

The table is adjusted by a screen value at offset `0x80` of the screen structure. ID 9 gets format bits `0x11` and flag 2 ORed in when it is 0 or 1, giving `0x7b5`; ID 12 only when it is 1, giving `0x17b9` (the trace's ID 12 word). Records with bit 11 set (IDs 14 to 16) are installed only when it is 1 (0x5e367468). `mgrasInit` takes it from bits 17:16 of the `MgrasFlag` entry of the video timing table (`/var/X11/Xvc/Impact%d_TimingTable`): 3 gives 1, 2 gives 0, 1 gives 2, 0 gives 3 (0x5e3db7a4 to 0x5e3db7d8, 0x5e3dbd38 and 0x5e3dbde0); before that lookup it holds a default of 1 or 2 (0x5e3d3744). Established by disassembly; what the two bits describe is unknown.

The traced ID 17 word `0x1419` is ID 12's `0x17b9` with the colour map block (bits 9:5) set to 0, so other IDs probably get bit 12 from a reserved word (inferred from that one value). The words `0x17a8`, `0x17b9`, `0xc13`, `0xfb5`, `0xfb7` and `0x1419` appear in none of the held `glx.so`, `libGL.so` or `libGLcore.so` (IP28GR432) as data words or load-immediates. [Packed colour](../mgras/packed-colour.md#main-mode-words-in-the-irix-x-server) reads the matching table in `impactsr.so` with each word paired to the following number; in `impactpc.so`, `vc3Init`'s stride shows the ID and flags precede their word.

## Kernel routines

Addresses are IP30 6.5.22 `mgras_init.o`; the IP27 and IP28 builds write the same values.

- `MgrasInitDac`, at 0x2590.
  Pulses the mode port with 3, 2, 3, unlocks with register 5 value `0x89`, writes the start-up values listed above
  with command 2 `0xec`, then loads 256 gamma rows of `4 * i + 2` into every channel, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.
- `MgrasInitXMAP`, at 0x2c2c.
  Selects every pixel processor, sets config byte 1 to `0x48`, writes `0x653` at index `0x1c` of the DIB port and
  `0x10214` to the RE-PP control, writes the config with the bypass bit, clears both buffer selects, writes 8 to all
  32 main mode entries and 0 to the 8 overlay entries, and writes the config without bypass as `0x8073f` plus the
  engine count less one in bits 21:20, established by disassembly.
  Builds: `6.5.22/usr/cpu/sysgen/IP27boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`, `6.5.22/usr/cpu/sysgen/IP30boot/mgras.a(mgras_init.o)`, `usr/cpu/sysgen/IP28boot/mgras.a(mgras_init.o)`.

## Server routines and binaries

All are in the 6.5.0 `impactpc.so` (sha256 prefix `e501c75dc120`) unless an entry says, read by disassembly and in
the decompiled listings under `software/xsgi/decomp/`.

- `rrmBindRNToClip`, at 0x5e38dbc8.
  Attaches a rendering node to a window. On first use it allocates a `0x4c`-byte window record, stores the node ID
  at offset `0xc`, the request flags at `0x20` and the mode argument at `0x24`, counts the reference and finds the
  window a display ID, established by disassembly.
- `rrmProcessRequestQueue`, at 0x5e390034.
  Takes the first window off the screen's queue (head at `+0x8c`, links at `+0x34` and `+0x38`), gets it a display
  ID, stealing one if none is free, and calls the screen slots at `+0x24` and `+0x1c` as the flags at byte 5 ask.
  It carries no mode word and returns whether more windows wait, established by disassembly.
- `SetDIDMode`, at 0x5e3921f8.
  Validates a window's mode for its display ID and saves flags and word in the 36-byte record for that ID, as
  described above, established by disassembly.
- `SetReservedID`, at 0x5e393c24.
  Moves a window onto a reserved display ID, loading the saved flags and word from record offsets `0x18` and
  `0x1c` and clearing bit 3 of the record it left, established by disassembly.
- `mgrasInitDIDState`, at 0x5e3d5e28.
  Zeroes the mode word of each main record and gives overlay records request flags `0x3c00`, the starting point the
  reserved table fills in, established by disassembly.
- `mgrasInit`, at 0x5e3d358c.
  Screen start-up: it turns bits 17:16 of the timing table's `MgrasFlag` entry into the screen value at `+0x80` that
  adjusts the reserved mode words (0x5e3db7a4 to 0x5e3dbde0), established by disassembly.
- `impactpc.so`, the display server's board driver.
  It builds every main and overlay mode word from the visual, the colour map group table at 0x5e50bc70 and the
  23-record reserved table at 0x5e5085c8, and reports each back to the kernel with request 1017 at 0x5e4a4a68, established by disassembly.
- `libGL.so` (IP28GR432), the client OpenGL library.
  It binds contexts to windows with rendering-manager requests 1000 to 1003 (1003 at 0xd9bcc70) and 1024 and holds none of the server
  words `0x17a8`, `0x17b9`, `0xc13`, `0xfb5`, `0xfb7` or `0x1419`, established by a search of its code.
- `libGLcore.so` (IP28GR432), the client renderer.
  It holds none of those six words as data or immediates and sends no ioctl 1008, so it draws into whatever the
  server's window mode already describes; its one immediate 1008, at 0xdaff9f4, is a sixth argument, not a request, established by a search of its code.
- `0x6d670001`, the reserved-ID ioctl.
  For each of the 23 reserved records it carries the display ID and mode word to the kernel before the same pair
  is recorded in the server, established by disassembly of `vc3Init` at 0x5e366e20.
- `0x6d670023`, the colour map load ioctl.
  The kernel copies a flag halfword, a count of 1 to 8192 and that many 6-byte records, takes the board's locks and
  loads them; a count outside the range fails with error 22. Established by disassembly of IP30 `mgras.o` at 0x5980.

## Checks and errors

The diagnostic fails the XMAP unit when: the revision reads other than 0 or 1; the low nibble of the FIFO capacity read is not 1; any read-write register does not return the pattern written through its mask. It runs the same test for each pixel processor in turn (0 and 1 on one engine; 0 to 3 on two). The diagnostic's own hardware header defines the revision index as 4 and the capacity index as 8, and the XMAP test stores each in the index port and then reads the config port (checked in the IRIX 6.5.7 diagnostic source; this agrees with the Origami datasheet `mgras-raster-display.md`'s reading of the Octane listing and with the repository's reading of the kernel's board-information routine). The values `0x24` and `0x28` that [CMAP.h](CMAP.h) carried for the two are not window offsets: they are the diagnostic's own register-table codes, the config port's select code `0x20` plus the index (4 and 8). The header now gives the indices 4 and 8, established from the diagnostic's definitions. E-series captures read 4 at index 4, which the diagnostic would fail; the difference is recorded on the [board identity page](../mgras/board-identity.md#revision-codes). Nothing is raised by the chip: software finds faults by read-back or by missing video.

## Top-of-scan word and the refresh registers

The top-of-scan word (index 4) carries bit 14, which forces the composite-blank signal while the palette is written; `0x3ff` without the bit lets the colour map drain its FIFO ([ordering rules](behaviour.md#ordering-rules-and-workarounds)). The library also writes the retry time, RE-PP control and the refresh control (index `0x20`) here; their start-up values are in the bring-up page. Pixel-processor synchronisation through the RE-PP register is on the [pixel processor bring-up page](../pp1/behaviour.md#synchronising-the-raster-engine-and-the-pixel-processor).

## Interrupts, DMA and byte order

None of the three has an interrupt line or a DMA master. The DAC and the colour maps are fed by the host interface's display-bus DMA on HQ4 boards in the diagnostic only (inferred control word). Byte order: host stores are big-endian and the first byte put on the display bus is the most significant byte of the store (inferred from the colour map data layout and the swapped address halfwords). Address ports take their halfwords byte-swapped, the DAC palette takes the high eight bits then the low two of each value, and the colour map data port takes red first.

## Still unknown

| Unknown | What would settle it |
|---|---|
| Power-on contents of the DAC palette RAM and of the XMAP (the DAC's registers are in its data sheet, above) | A read before the PROM writes it, or the XMAP data sheet, which is not held |
| What main mode bits 11 and 12 and overlay bits 9:8 do | Set each bit on a board and read the screen |
| Which buffer a select bit shows | A known pattern in each buffer and a read of the screen on a board |
| The XMAP revision convention on E-series boards | Run the diagnostic's XMAP revision check on such a board |
| Byte lane used by a byte access to the DAC address port | One byte write at each lane followed by a register read on a board |
