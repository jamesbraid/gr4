# MGRAS microcode download: host interface and geometry engines

How IRIX puts the host-interface program and the GE11 program on an IMPACT board, in the order it does it, which file each board takes, and what the board does afterwards. The PROMs load no microcode (`devices/mgras/prom-handoff.md`), so everything here is the job of a driver that wants level-B and level-C behaviour. The register words are in [HQ3.h](../../devices/hq3/HQ3.h) and [GE11.h](../../devices/ge11/GE11.h); the instruction word is in [program-format.md](../../devices/ge11/program-format.md). File names with hashes, the byte layout of every file and a step table with the address of each store in the shipped loader and kernel are in [microcode-files.md](../ucode/microcode-files.md); what the host-interface program does with a command is in [geometry-tokens.md](../../devices/ge11/geometry-tokens.md).

## Sources and grades

- **Loader.** `usr/gfx/gfxinit` of the June 1998 base set (SHA-256 `844c396b357a8207f3483f2a3cf7f4068b5701e8b931e703dfa20b6a2856a13b`, n32, stripped), routine `mgras_init` at `0x10009598`, read as disassembly with its global-offset-table slots resolved. The 6.5.30 `gfxinit` (`add7430a5ae4cc7f5eda546d9288e9505a32a8cabdafa37dec27e85d903a9c4a`, not stripped: its `mgras_init` is named) carries the same twelve file names and the same messages, and its selection code and request order were read as disassembly for this page: they match the base set's (next sections).
- **Kernel, 6.5.0 Indigo2 build.** Under `usr/cpu/sysgen/IP28boot/`: `mgras.o` holds the user-buffer wrapper `MgrasDownload` (`0x215c`) and `MgrasStart` (`0x22d4`). The two download routines are in `mgras_init.o`, `MgrasDownloadHQ3Ucode` (`0x432c`) and `MgrasDownloadGE11Ucode` (`0x4404`), with `MgrasGatherInfo` (`0x8a8`).
- **Kernel, 6.5.30 Octane and Origin builds.** `mgras.a` of `IP30boot` (SHA-256 `32a535dc...4f330f4614`) and `IP27boot` (`c3b1faac...e7b8e7134f`), the same two routines disassembled and compared with the 6.5.0 ones.
- **Public source tree, by role.** The platform's graphics support library (a later release than the objects above), which carries the kernel-side form of both download routines, and the on-board diagnostic's own host-interface download routine, hardware structure header and constants. Facts taken from it are written here in our own words and marked **source-derived** where no shipped binary shows them. The shipped header `usr/include/sys/gfx.h` for the ioctl numbers and the download argument record.
- **Files.** `usr/gfx/ucode/` of the 6.5 base set and of the 6.5.30 overlay set. The 6.5.22 network-install set is also held: its install record for the overlay (`eoe_6522m`) lists every file below with size and checksum, and the host-interface images and listings, `gfxinit` and the Indigo2, Origin and Octane `mgras.a` archives were unpacked from it. The 6.5.22 `gfxinit` (SHA-256 `dd11658e213b9552cd994c63f39bb9c61420281175f530abacfa68654e18dd9f`, 177,372 bytes, stripped) is a different build from the base one (191,920 bytes).

Grades. **Software expectation** (workspace legend) means read at the address given in a shipped object or loader, or what the software assumes the board does (a comment, a test's design): it is what the software does, not what the board does. **Source-derived** means a fact only the public source tree states (a name, a reason, a constant the objects do not show); it is a software expectation at best and never rests alone on an object. **Inferred** follows from software expectations by stated reasoning. **Unknown** is not derived. No row here is **observed** (no board capture is held) or an **approximation**. Anything the board does with the words is the board's, and is unknown unless a row says otherwise.

## The loader's order

`gfxinit` walks the boards. For each board it attaches (`GFX_ATTACH_BOARD`, 103), maps (`GFX_MAPALL`, 110), calls the board's set-up hook, sends `GFX_INITIALIZE` (106), calls the board's download hook, sends `GFX_START` (107), calls the board's after-start hook and detaches (104). For IMPACT the download hook is `mgras_init`. This board walk is **inferred**: the main loop of `gfxinit` was not re-read for this section. The kernel side of `GFX_INITIALIZE` is `MgrasInitialize` (`MgrasReset`, `MgrasRetraceInit`, `MgrasInitHQ`, the interrupt vectors, and `0x4400e200` to `0x050018`); the side of `GFX_START` is `MgrasStart`.

`mgras_init(fd, info, ucode_dir, verbose)` does the following, with `info` the board record that `GFX_GETBOARDINFO` returned:

1. Return at once when the record's geometry-engine count (byte +0x2b) is zero. With no geometry engine nothing is downloaded, not even the host-interface program.
2. Run `chkconfig impact_trace`. When it reports on and `/usr/gfx/MGRAS/ge11dump` can be opened, run that dump program, send `GFX_INITIALIZE` again and use the `_DB` files below. When it is off, or the dump program is absent, use the plain files. The reason for the second initialise is not shown.
3. Pick three paths under the microcode directory (default `/usr/gfx/ucode/`): a GE11 image, an HQ3 image and an HQ3 listing, by the table below.
4. HQ3: open, `fstat`, `mmap` the image, `ioctl(GFX_DOWNLOAD)` with the record `{length, address, 3, 0, 0, 0, 0, 0}`. The third word is the kind: 3 is the host-interface program (the header calls the field the file's magic number).
5. GE11: the same with kind 11 (`0xb`) for the GE11 image; the message prints the length and length / 12 lines.
6. Open the HQ3 listing (`.u`), read its first 2092 bytes (11 header words and the 512-entry token table, see below) and build twelve words for `ioctl(0x6d670009)`, which the loader's own failure text names `MGRAS_GE11_CONFIG`.

Software expectation from the 6.5 base `gfxinit` (SHA-256 above): `mgras_init` sends the host-interface request (record kind 3, at `0x100097d0`), then the GE11 request (kind 11, at `0x100098c8`), then the `0x6d670009` request (`lui $a1, 0x6d67` and `ori $a1, $a1, 9` at `0x10009afc`, passed to the same call slot with the fd and a twelve-word buffer). That call slot is used nowhere else in the routine, so no other request sits between them. Re-read in the 6.5.30 `gfxinit` (`mgras_init`): the host-interface request (kind 3) is at `0x10009554`, the geometry-engine request (kind 11) at `0x10009638`, the 2092-byte listing read at `0x1000966c`, and the `0x6d670009` constant is built at `0x10009888`; the order is the same. The 6.5.22 `gfxinit` carries the same twelve file names and the same three request constants in the same order: kind 3 built at `0x10009500`, kind 11 at `0x100095d8`, `0x6d670009` at `0x10009870` (**software expectation** for the constants and their order; the selection tests were not re-read, so that the choice table below holds for 6.5.22 is **inferred** from the base and 6.5.30 loaders agreeing). Whether the board needs the order is unknown for the host-interface program against the geometry engines; see the order paragraph below.

### Which file, software expectation

The choice is made by `gfxinit`, in user space, from the board record; the kernel is told only the kind (3 or 11), the address and the length. Software expectation in both the base and the 6.5.30 `gfxinit`: the same tests in the same order (count of geometry engines zero: stop; two engines and one raster engine: the first-generation names unless the product is 2 or 3; product 2 or 3: the HQ4 names; otherwise geometry-engine revision above 1: the revB names; otherwise the first-generation names), then the `_DB` choice from the `impact_trace` flag.

The record fields are product ID (byte +0x28, from bits 6:5 of the top byte at `0x072488`), geometry-engine count (+0x2b), raster-engine count (+0x2c) and geometry-engine revision (+0x38, stored by the probe in [board-identity.md](../../devices/mgras/board-identity.md), 0xff when it failed).

| Condition | GE11 image | HQ3 image | HQ3 listing |
|---|---|---|---|
| product ID 2 or 3 (every captured Octane and Origin board; the Indigo2 board is product 0) | `ge11_revB_HQ4.bin` | `hq3_revB_HQ4.bin` | `MGRAS/hq3_revB_HQ4.u` |
| other product, GE revision 2 or more, not (two GEs and one RE) | `ge11_revB.bin` | `hq3_revB.bin` | `MGRAS/hq3_revB.u` |
| other product, GE revision below 2, or two GEs and one RE | `ge11.bin` | `hq3.bin` | `MGRAS/hq3.u` |

With `impact_trace` on and the dump program present, each name gains `_DB` before the suffix (`ge11_revB_HQ4_DB.bin`, `hq3_DB.bin`, `MGRAS/hq3_revB_DB.u` and so on). The loader never reads the HQ chip's own revision (bits 31:28 of the word at 0).

What the `_DB` files add is read from the images and listings in the section after the file table. Short form: they are debug builds of the same programs, chosen when `chkconfig impact_trace` is on so that `ge11dump` has something to read.

### The files held

| Release | Files |
|---|---|
| 6.5 base (June 1998) | all twelve names above (six GE11 images, six HQ3 images, six listings under `MGRAS/`), in `usr/gfx/ucode/`; the GE11 sources (`mgras_ge*.hex`, `.u`) are under `MG/` |
| 6.5.30 overlay | only `ge11_revB_HQ4`, `ge11_revB_HQ4_DB`, `hq3_revB_HQ4` and `hq3_revB_HQ4_DB`, with their listings and sources; the other eight names are not replaced |
| 6.5.22 overlay (`eoe_6522m`) | every name in this table is replaced, and the other IMPACT files with them: the six GE11 images (712,704 bytes each), six host-interface images (20,480 bytes), six listings (58,914 bytes, 59,154 for the two HQ4 ones), the twelve `MG/` sources and six `mgras_geif*.u` files, `MGRAS/HQ3/ge11dump.HQ3` and `MGRAS/HQ4/ge11dump.HQ4` (62,372 bytes each, against 54,180 in the base set), `gfxinit` and `mgras.a` for IP22 (279,140), IP27 (413,524), IP28 (352,516) and IP30 (408,084). Every one has a different checksum from its base-set copy. The overlay does not list `MGRAS/bin/ctxswd`, so the base copy stays. There is no IP35 `mgras.a`, only the stub archive. Software expectation from the install record. |

The two 6.5.22 HQ4 host-interface images are byte for byte the 6.5.30 ones (SHA-256 `5305381ff8b74bc21862afc4b783e90f8653a1f278fc06d1e3406b8b9ff03c6d` for `hq3_revB_HQ4.bin`, `94234e97acb513cd2cdbe10d3c8d6245b16ca53df8c980406519abbe053891b1` for the `_DB` one). Only the listings' build-date banners differ (October 2003 against July 2006). So 6.5.30 changed nothing in the HQ4 host-interface program since 6.5.22 (software expectation by hash), and the six base-set images (April 1998) are all older builds. The 6.5.22 GE11 images were not unpacked; their install-record checksums differ from the base ones'.

Sizes: every GE11 image is 712,704 bytes (59,392 twelve-byte lines, `0xE800`), every HQ3 image 20,480 bytes (5,120 words, against a 6,144-word RAM). The 6.5.30 HQ4 images have the same sizes and different contents from the base set's.

## What the `_DB` files add

Compared `X` against `X_DB` for the host-interface images and listings in the base set and in the 6.5.22 overlay (three pairs each) and in the 6.5.30 overlay (the HQ4 pair), and for the GE11 sources in the base set (three pairs; the Octane pair read in detail). Every pair shows the same thing.

- **Host-interface program: same code, a larger context area.** The `_DB` image has the same length and every source line sits at the same address in both listings (4,236 lines in the 6.5 base HQ4 pair). 305 of its 5,120 words differ (299 to 304 in the other pairs), and in every one only the 16-bit operand differs, not the opcode byte. The listing's symbol table (the 512-entry area the loader reads) differs in 47 entries in every pair. Among them are the per-context base and size: `0xb27` and `0x1833` in the plain 6.5 base HQ4 listing, `0xc31` and `0x1a58` in the `_DB` one. In every pair the base moves up by `0x10a` words and the size by `0x225` (549) words, so the context count the loader computes, `(0xc000 - base) / size`, falls from 7 to 6 in every pair. The other differing entries and operands are mostly the same kind of address moved by a constant (the commonest shifts are +127, +27 and +133 words, 74, 32 and 25 operands). Reading: the `_DB` program keeps more per-context state, shifting the data addresses its instructions use, with no change to the instruction sequence. **Inferred** (the shift is measured; what the extra state is, is not known).
- **Geometry-engine program: an enlarged output module.** Every `_DB` source is 155 words longer than its plain twin, in all three pairs. The module `out` grows from 18 to 176 words (lengths taken from the listing's line table) and the evaluator modules `ueval1D`, `ueval2D` and `umatrix` each gain 9. Addresses after each insertion move. Reading: the `_DB` geometry program writes more of its state to the output FIFO. **Inferred**: the module name and size say so, the body was not decoded.
- **Selection.** `gfxinit` picks the `_DB` set only with `impact_trace` on and `/usr/gfx/MGRAS/ge11dump` present, and then runs that dump program before loading. That fits a program built so the dump program can read its state; nothing else in the loader explains the second `GFX_INITIALIZE`. **Inferred**.
- **Both programs start the same way.** The first words and the entry jump are identical in the plain and `_DB` images ([next section](#where-the-program-starts)), so a driver that does not trace can ignore the `_DB` files. **Inferred** from that and from the loader's choice: the board needs no `_DB` file.

## The host-interface program, software expectation

`MgrasDownloadHQ3Ucode(base, image, length)` in the kernel objects. The library's form of the routine divides the length by four and so drops a trailing partial word (source-derived); the 6.5.0 object rounds the length up to whole words. The shipped files are whole words, so the two agree on them:

1. For `i` from 0 to the word count minus one (6.5.0 object: `(length + 3) / 4` words; the library form, source-derived: `length / 4`): 32-bit store of image word `i` to board offset `0x040000 + 4 * i` (the microcode RAM, [HQ3.h](../../devices/hq3/HQ3.h)). The word is stored whole; the RAM keeps 24 bits.
2. Read each word back, mask both sides to 24 bits, count mismatches. Return the count.

The 6.5.0 `mgras_init.o` routine (`0x432c`) is this loop, with a cache-barrier no-op in each store. The Octane and Origin builds (HQ4) store at `0x050000 + 4 * i` instead: the loop's base register is loaded with `lui 5` in `MgrasDownloadHQ3Ucode` of the 6.5.22 and 6.5.30 IP27 and IP30 `mgras.a` (`mgras_init.o`), against `lui 4` in the 6.5.22 IP28 (Indigo2) one. The kernel's `MgrasDownload` maps the user buffer, calls this routine with print off, and reports 5 on a nonzero count. It does not touch the stall bit around this download (the geometry-engine routine does, below). The IDE diagnostic's own download routine does set the stall bit first and takes a table of address and word pairs, the word shifted right by 8; that is a different file format and not what the kernel loads.

Establishing the format of the image: one big-endian 32-bit word per instruction, 24 bits used; the `.u` listing's container is described by `retools/tools/gr4/hq_ucode_disasm.py`.

### Starting it, software expectation

No program-counter write exists in the kernel objects read: the only reference to board offset `0x046000` in the six 6.5.0 objects is a debug dump's read (`mgras_hqlook`, `mgras.o` `0x75c8`). The start is the stall bit. In the host-interface configuration word (`0x050000` on the Indigo2 board, `0x011000` on the XIO boards) bit 3 is `HQ3_UCODE_STALL` (diagnostic header). In the 6.5.0 `mgras.o`, `MgrasStart` writes `0x7e8c` (HQ3 build) or `0x108c` (HQ4 build) to that word. When a kernel option supplies a number, it writes `((n & 0x3f) << 9) | 0x8c` instead. It then ORs in the whole geometry-engine count byte (+0x2b, not only bits 1:0) and clears bit 3: `(value | numge) & ~8`. With no geometry engine bit 3 stays set. That clearing is what lets the program run. That the program then starts at its word 0 is inferred; the evidence is in the next section. Before that store `MgrasStart` queues two tokens in the command FIFO, `0x0000ff04` with the engine count byte and `0x00008c04` with the raster-engine count byte shifted right by one (both objects, engine-count token first), so the program's first commands are those two ([geometry-tokens.md](../../devices/ge11/geometry-tokens.md#kernel-tokens-and-the-geometry-engine-addresses-they-reach); the stores' addresses are step 15 of the [load table](../ucode/microcode-files.md#load-sequence)). The 6.5.30 Octane object also ORs `0x40000` (bit 18) into the word (`or` at `0x21e8` of `MgrasStart` in the IP30 `mgras.o`); what the bit does is unknown.

### Where the program starts

**Software expectation for the diagnostic, inferred for the shipped program; not established.** No shipped code reads the program counter after the stall bit clears, and none writes it.

- **Word 0 is a jump to an initialisation routine in every image.** In all fourteen host-interface images examined (six of the base set, six of the 6.5.22 overlay, the two HQ4 images of 6.5.30), word 0 is `0x838268` (jump to `0x268`) and word 1 is zero. The listings' line tables put words 0 and 1 at the first lines of the main module (`hq3main`, lines 34 and 35). The routine at `0x268` begins with the words `0x03803f`, `0xce2001`, `0xcf2001`, `0x460024`, `0xcd2001`, loads more pointer registers, and jumps to `0x8fb`, a routine of the miscellaneous module `hq3misc` that stores a long run of default values (among them the immediate `0x3f80`, the high half of 1.0 as a single). That reads as a power-up initialisation of the sequencer's registers and default state. **Inferred**: the instruction meanings are not decoded.
- **The diagnostic's own program starts the same way.** The IDE host-interface tests download a small program of address and word pairs. It puts a jump at word 0 as well, to its own routine at `0x241`, and that routine's first five words are the same five words as the shipped one's, followed by the word `0x200200`, which also ends many shipped routines. The tests never write the program counter: it is read by every one of them and written by none (a planning note for the tests says to set it before starting, and the code does not). They clear the stall bit and then send command tokens, polling the counter against the branch target they read from the jump slot of the token they sent (the slot of token `t` is the word at `2 * t`). So the tests assume that clearing the stall bit starts the program at word 0 with no write to the counter. **Software expectation**; the tests' own result on a board is not held.
- **A caveat for token 0.** The jump slot of token `t` is at word `2 * t` in the diagnostic's program, and 301 of the 510 even words from 4 to 1,022 in the shipped HQ4 image are jumps too. Word 0 is therefore also where a header with token 0 would go, and [HQ3.h](../../devices/hq3/HQ3.h) numbers one OpenGL command 0. Whether the board dispatches that command to word 0, or the table starts at word 2, is **unknown**. It does not change the start question: the first word the program executes after the stall clears is still word 0 if the counter is not written.
- **What stays unknown.** The counter's value when the stall clears (nobody reads it before the first token); whether clearing the stall bit after a program has run resumes where it stopped instead of restarting (the kernel clears it once, after loading); whether the counter register is writable (the XIO group's offset for it is unknown too).

## The geometry engine program, software expectation

`MgrasDownloadGE11Ucode(base, image, length, numge, ...)`. Skipped (returns 0) when the kernel option `mgras_noge11bin` is set or `numge` is 0. Constants below are read in the objects; where the diagnostic's hardware header gives the same value it is not cited, and where it differs the difference is marked source-derived; the HQ4 builds differ only where marked.

1. Save the host-interface configuration word and the GIO word. Set configuration bit 3 (stall).
2. For each engine 0 and 1 (up to `numge`): select it in configuration bits 5:4 (2 for engine 0, 3 for engine 1), write the configuration word and read it back to flush the synchronising FIFO. The engine's diagnostic ports are data and address words at `0x050040`/`0x050044` (engine 0) and `0x050048`/`0x05004c` (engine 1) on HQ3, `0x058040` and following on HQ4. Set bit 6 (`HQBUS_BYPASS`) of the GIO word. Wait 25 microseconds.
3. Write the address port with `0x200000` (microcode base). Then for each 12-byte line write its three words, in file order, to the data port, waiting after every store until the HQ synchronising FIFO is empty (bit 0 of `0x070104` on HQ3, `0x020200` on HQ4).
4. Verify unless the option `mgras_noverify` is set: write `0x40038` (diagnostic mode) to the address port and `0xd1` to the data port (`DIAG_MODE` bit 0 plus the output-FIFO watermark; the 6.5.0 and 6.5.30 objects use `0xd0` as the watermark; the diagnostic's header says `0x70`, source-derived). Two passes, each starting at line `pass`: write the start address plus `pass`, write `0x80000000 | lines` to the address port, set and clear the board configuration word's force-status bit (`0x62000000` then `0x60000000` at `0x062408` on HQ3, `0xea000000` then `0xe8000000` at `0x072408` on HQ4, with 50 ms waits around the stores), then read the output words. Each pass checks three of every six file words (word 0, the low byte of word 2 and word 4, counted from the pass's own first line), and the second pass starts one line later, so between them all but one word of the file is checked. The word counts and offsets of this rule are read in the object loop (`0x490c` to `0x49d4`, IP28). HQ3 waits for the flag-set bit `0x40000` before each read; HQ4 does not (both read in the objects); the reason, that the flag is unreliable on HQ4, is source-derived. The read-back port is `0x05022c`/`0x050230` on HQ3 and `0x05822c` on HQ4.
5. Write the address port with `0x40038` and the data port with the watermark alone, ending diagnostic mode.
6. On a mismatch count of zero, every store below goes to the engine's diagnostic ports, not to board offsets (the board's `0x040000` window is the host-interface microcode RAM). Address port gets `0x200000`, data port gets line 0's three words again (resets the engine's program counter). Address port gets `0x40010`, data port gets `0x100` (source-derived: the diagnostic pin is made an output). Address port gets `0x40018`, data port gets the cram trim word. Address port gets `0x40000` (the engine's diagnostic execution address), data port gets `1` (GO, latency 4). The three addresses are engine-internal register addresses ([GE11.h](../../devices/ge11/GE11.h) names `0x40010` diagnostic select and `0x40018` output-FIFO tag configuration; the source tree calls the latter the cram trim, source-derived, so the names disagree). Each store waits for the synchronising FIFO. The cram trim word is `0x9b61` when the routine's sixth argument (kept at `64(sp)` after the test at `0x44a0`) is zero and `0x493` otherwise. The only caller, `MgrasDownload` (IP28 `mgras.o` `0x2278`, IP30 `0x1fa8`), loads a literal 2 into that argument register just before the call but the instruction in the call's delay slot (`slt`, IP28 `0x227c`, IP30 `0x1fac`) replaces it with the result of `2 < engine revision` (`info` +0x38) before the callee runs. So the trim is `0x493` for an engine revision above 2 and `0x9b61` otherwise. On a nonzero count, no start is sent and the routine counts an error for that engine.
7. Restore the configuration and GIO words.

The revision probe uses the same routine with a 0x300-byte program (64 lines, `gevers_ucode`) and the trim word `0x9b61`, then reads the revision from the read-back words (on the XIO boards `0x028000` and `0x028004` after a 13 microsecond wait, [board-identity.md](../../devices/mgras/board-identity.md)); that result becomes the record's byte +0x38. It runs before any file is loaded, in `MgrasGatherInfo` at board attach.

#### The revision-probe program, `gevers_ucode`

`gevers_ucode` is the `.data` object of 0x300 bytes at `+0x108` in `mgras_init.o` (`+0x60` in the 6.5.22 IP28 object). It is 64 lines of three 32-bit words (bits 31:0, 63:32, then bits 71:64, the order of the `.bin` images), SHA-256 `cdc447a0c759065091a0d5f85ea027f472a1d5826b2803f6c78cea9709b1b0c1`, byte-identical in the 6.5.22 IP27, IP28 and IP30 objects and the 6.5.30 IP27 and IP30 objects. Software expectation. The 72-bit words, written with the top byte first, with the engine decode table's reading of the one 32-bit immediate field each carries:

| Lines | Word (bits 71:0) | Immediate |
|---|---|---|
| `0x00`, `0x01`, `0x06`, `0x07`, `0x0f` to `0x13`, `0x16` to `0x22`, `0x25` to `0x27`, `0x29` to `0x33` | `0x000000000000000000` | 0 |
| `0x02` | `0x7039c007c88cf80000` | 0 |
| `0x03` | `0x77fa41e7c881780000` | 0 |
| `0x04` | `0x77fa41e7c881520018` | `0xfffe0018` |
| `0x05` | `0x77fa41e7c881d80000` | 0 |
| `0x08` | `0x78205fe7c240000000` | `0x40000000` |
| `0x09` | `0x78205fe7c002200000` | `0x02200000` |
| `0x0a` | `0x78205fe7c142202000` | `0x42202000` |
| `0x0b`, `0x0c` | `0x7bc08007e000000000`, `0x7bc18007e000000000` | 0 |
| `0x0d` | `0x77fa41e7c881200000` | 0 |
| `0x0e` | `0x77fa41e7c8811b0000` | `0xffff0000` |
| `0x14` | `0x77fa43bfc880f80000` | 0 |
| `0x15` | `0x77fa43bfc880f80001` | 1 |
| `0x23` | `0x62808647ea0027dd80` | 0 |
| `0x24` | `0x63c28647aa0027dd80` | 0 |
| `0x28` | `0x77f24007c880f80027` | `0x27` |
| `0x34` to `0x3f` | `0xfebaadcafebaadcafe` | fill |

Software expectation for the words, the immediates (read from the decode table, whose reading is a fit to the six shipped programs, not an assembler) and the fill. The immediate at line 4, `0xfffe0018` (the 18-bit field `0x20018` in bits 17:0, sign-extended as GE11.h reads 18-bit addresses), is the address that [GE11.h](../../devices/ge11/GE11.h) gives for special register 6 (`CHIP_REV`); that is the only evidence in the object that the probe reads that register, and what the other lines do is unknown. Whether the read at `0x028000` has side effects is unknown: the kernel's only reads of the pair are the two after this program's wait, and nothing in the object says what the board does on the first.

Grades. The word order, the verification, the two start-up steps and the delays are software expectation (both objects). Resting on the source tree alone: the names of `0x40010`, `0x40018` and `0x40000` as the engine's diagnostic-select, cram-trim and execution-control registers (source-derived, plus [GE11.h](../../devices/ge11/GE11.h)), the pin and flag remarks above, and the library's division by four; no shipped binary shows any of them. The meaning of the trim values is unknown.

## A driver that is not IRIX: the sequence and its grades

For a driver that loads both programs from the user's own files. Each step names its grade; the stores and values are in the sections above.

| Step | What | Grade |
|---|---|---|
| 1 | Skip everything when the board record's geometry-engine count is zero. | software expectation |
| 2 | Choose three files from the product, the geometry-engine count, the raster-engine count and the geometry-engine revision (table above). | software expectation (selection is a `gfxinit` decision, not the board's) |
| 3 | Have the stall bit (bit 3 of the host-interface configuration word) set. The host-interface download does not set it; the initialise request before it writes the configuration default, whose bit 3 is set: `0x7e8c` ORed with the engine count in the 6.5.0 Indigo2 object (`MgrasInitHQ`), `0x108c` ORed with the count in the 6.5.30 Octane object. So load a freshly initialised board with the program stalled, and set the bit yourself on any other board. | software expectation for both objects |
| 4 | Host-interface program: 32-bit stores of every word, in file order, to microcode RAM at `0x040000 + 4 * i` (Indigo2 group; `0x050000 + 4 * i` on the Octane and Origin boards), then read each back, mask to 24 bits, compare. No wait between stores is coded. | software expectation |
| 5 | Geometry engines, one at a time: select, set `HQBUS_BYPASS`, 25 microseconds, write the three words of each 12-byte line to the data port with a sync-FIFO-empty wait after every store, verify through diagnostic mode (two passes), end diagnostic mode, rewrite line 0 to reset the engine's program counter, then through the diagnostic address and data ports: `0x100` at engine address `0x40010`, the trim word at `0x40018`, `1` at `0x40000` (step 6 of the engine section; these are engine-internal addresses, not board offsets). A nonzero mismatch count sends no start. | software expectation; meaning of the three start writes unknown |
| 6 | Clear the stall bit with the geometry-engine count ORed into the configuration word (the start of the host-interface program). | software expectation as the write; that the program then runs from word 0 is a software expectation of the diagnostic and inferred for the shipped program ([evidence](#where-the-program-starts)) |
| 7 | Tell the kernel (IRIX only): twelve words from the listing's header. A non-IRIX driver needs the same two numbers for its own context sizing: base and size in the listing's header at the offsets in the table below. | software expectation |

Order and waits.

- **Host-interface program before or after the geometry engines.** `gfxinit` loads the host-interface program first and the geometry engines second. The geometry-engine routine sets the stall bit itself and touches only the diagnostic ports, the synchronising FIFO bit and the board configuration word, never the microcode RAM or the program. **Inferred:** the geometry-engine load does not need the host-interface program loaded, and a loaded but stalled program is not disturbed by it. Not shown on a board.
- **Program counter.** The host-interface program has no counter-reset write in any shipped code read. A counter register is read at `0x046000` (Indigo2 group) by a debug dump, and the diagnostic's exerciser tests poll it to find out where the program has stopped (software expectation: the counter reads back the running address). That the stall bit's clear starts the program at word 0 is a **software expectation** of the diagnostic and **inferred** for the shipped program: word 0 of every image is a jump to an initialisation routine ([section](#where-the-program-starts)). That is not a read of the counter on a board, so it is not established. The geometry engine's counter is reset by rewriting its first line (software expectation).
- **Waits.** Software expectation: sync-FIFO-empty after every geometry-engine word; 25 microseconds after setting the bypass bit; 50 milliseconds around each force-status pulse of the verification; 13 microseconds before the revision read. No wait is coded between the host-interface stores or after the start stores.
- **Window.** Host-interface RAM at `0x040000` on the Indigo2 group and `0x050000` on the Octane and Origin boards (software expectation from the `lui` in each object's download routine), 6,144 words of 24 bits; the configuration word and the geometry-engine ports are at the XIO group's addresses given above.

## What the loader tells the kernel afterwards, software expectation

The twelve words of `ioctl(0x6d670009)` (their order, and the kernel's copy of them into the board record and its three consumers, are in [microcode-files.md](../ucode/microcode-files.md#the-loader-record-0x6d670009)) are read from the `.u` listing's header (the container is in `hq_ucode_disasm.py`: words 0 to 10, then 512 words of token-table entries; the loader reads the file bytes at the offsets below, no other part). Byte offsets, then the names the loader prints:

| File offset | Name | Value in `hq3_revB_HQ4.u` | `hq3_revB_HQ4_DB.u` |
|---|---|---|---|
| 896 | `glContextBase` | `0xb27` | `0xc31` |
| 900 | `glContextSize` | `0x1833` | `0x1a58` |
| (computed) | `glContextMax` | `(0xc000 - base) / size` = 7 | 6 |
| (constant) | `ge_get_data_token` | 162 | 162 |
| 148, 152 | `blockxy_start_offset`, `blockxy_end_offset` | `0x31a`, `0x31c` | same |
| 128 | `xfrsize_offset` | `0x2b2` | same |
| 384 | `re_fillmode_offset` | `0x286` | same |
| 1072 | `crambackup_offset` | `0xe2a` | same |
| 256 | `texmode1_offset` | `0x284` | same |
| 1068 | `emh_offset` | `0xc79` | same |
| 1180 | `em_screenres` | `0xb26` | `0xc30` |

The loader's text calls this area of the listing the microcode symbol table; `hq_ucode_disasm.py` reads it as the 512-entry command-token table (the offsets above are entries 21, 26, 27, 53, 85, 213, 214, 256, 257 and 284 of it). Which reading is right is unknown; the values are 12-bit numbers either way. The six HQ3-family listings give other values (for example `hq3.u` has base `0xa9b`, size `0x17a7`, 7 contexts). What the kernel does with the record is not read here. By their names they locate the context area and the raster-register shadows inside the host-interface program's data space; that reading is inferred.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| Whether the board itself needs the host-interface program loaded before the geometry engines (the loader's order is software expectation; the geometry-engine routine's independence of it is inferred). | A run that loads them the other way, on a board or a model that reproduces the stall and synchronising-FIFO behaviour. |
| Whether the stall bit's clearing starts the program at word 0 on a board, whether it resumes after a program has run, and whether the counter is writable. | A board read of the counter (`0x046000` on the Indigo2 group) after the start, or a model of the sequencer that reproduces the stall. The decoded program would show whether the routine at `0x268` is a reset routine; only the instruction word decode (see `hq_ucode_disasm.py`, which names three forms) would give that. |
| Whether a header with token 0 dispatches to word 0. | The decoded program, or one board read of the counter after sending that token. |
| What the extra state in the `_DB` programs is (the 549 words per context, the larger geometry-engine `out` module). | A decode of the geometry-engine output module and of the host-interface context-save routines. The shape of the change is software expectation above. |
| That the 6.5.22 loader's file choice matches the base one's. | Reading its selection tests (the constants, order and names are software expectation). |
| What the geometry engine does with the trim values and with `0x100` at engine address `0x40010`. | The chip description; not held. |
