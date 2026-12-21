# GE11 program image: container, records and listing

Also searched as: `ge11_revB_HQ4.bin`, `ge11.bin`, `ge11_revB.bin`, `ge.hex`, `mgras_ge.hex`, geometry engine
microcode file, GE image format, microcode container, `MgrasDownloadGE11Ucode`, `ge_symbols`.

The file layout the IRIX loader reads, the 12-byte record that holds one 72-bit instruction word, and the
listing format shipped next to it. What the bits of the word mean is on [program-format.md](program-format.md);
file names, sizes and hashes per release are on [IMPACT microcode files](../../software/ucode/microcode-files.md);
the load sequence is on [microcode download](../../software/kernel/microcode-download.md).

## Sources and grades

The container facts come from disassembly of the shipped IRIX loader and from parsing every held copy of the
InfiniteReality geometry image (a sibling chip family that shares the format). The MGRAS measurements come from
the flat `ge11_revB_HQ4.bin` and its listing, in the 6.5.30 and 6.5-base releases. **Software expectation** means the
loader or every held file shows it; **inferred** and **unknown** are as in the other pages. Bit 0 is the least
significant bit of the 72-bit word. No payload, listing line or symbol name is reproduced here; every number is
a measurement about a file.

## The container (InfiniteReality image)

**Software expectation.** A 44-byte header at offset 0 holds eleven big-endian 32-bit words.

| Word | Meaning |
|---|---|
| 0, high halfword | image type, read as a signed halfword and compared against three values |
| 0, low halfword | 3 in every held copy; the loader never reads it |
| 1, 2 | offset and length of region 1; the offset is always 44, so word 1 is also the header length |
| 3, 4 | offset and length of region 2, the section stream |
| 5, 6 | offset and length of region 3 |
| 7, 8 | offset and length of region 4 |
| 9, 10 | offset and length of region 5 |

Each offset equals the previous offset plus the previous length, and word 9 plus word 10 equals the file size
in every held copy, so a reader can refuse a truncated or wrong file. The loader uses two words only: the type
halfword, and word 3, to which it seeks. Region 1 is printable text that is not zero-terminated. For the 6.5.30
InfiniteReality image the regions are 69, 750276, 516448, 286 and 8618 bytes (total 1275741 with the header);
what regions 3 to 5 hold is **unknown**.

Region 2 is a stream of sections. Each starts with an 8-byte tag (destination byte offset and byte length, both
big-endian 32-bit) followed inline by the body. A length of zero ends the stream. The 6.5.30 image has two
sections, at destination offsets 0 and 147456, of 142032 and 608220 bytes.

Dispatch is on the image type, tested for each section. One type selects the operational-program handler, a
second selects another handler that refuses a third section, a third is logged and skipped without consuming
body bytes, and anything else increments an error count. The return value counts unrecognised sections, and the
caller ORs the per-file results.

Both handlers allocate the declared length, read exactly that many bytes with **no bounds check**, record a
16-byte descriptor, push the bytes, read them back to verify, free, and advance a destination accumulator. The
push writes the destination to one mapped graphics address, then stores `length >> 2` big-endian 32-bit words to
a second, with a synchronising instruction after each store. No transform, mask, swap or repack is applied. The
destination comes from the accumulator, not from the tag's offset field, so sections are staged back to back.
The two mapped addresses are host-interface registers; see [HQ4 host interface](../../software/kernel/hq4-host-interface.md).

**Unknown.** Why the operational handler stores the tag's offset divided by three in its descriptor (four times
the instruction index). The descriptor's consumer is not in any object held in this repository: the MGRAS loader
and kernel objects here take flat files, and the container loader is in the InfiniteReality graphics objects
(inferred from the format). A read of that consumer would settle it.

## The record and the 72-bit word

**Software expectation.** An operational section is a stream of 12-byte records, one instruction word each. Both section
lengths divide by 12 (142032 / 12 = 11836 and 608220 / 12 = 50685; 62521 records). The record holds the word V as
three big-endian 32-bit words, least significant first:

| Record bytes | Contents |
|---|---|
| 0 to 3 | V[31:0] |
| 4 to 7 | V[63:32] |
| 8 to 10 | zero in every program word |
| 11 | V[71:64] |

This was recovered by comparing each of the 96 record bits with each of the 72 listing bits over all 62521
aligned pairs: every listing bit has exactly one record bit agreeing at 1.0000, and the 24 unmatched record bits
are never set. 16880 words (27.0%) are all zero and 24752 are distinct. A word's index is its destination offset
divided by 12; the two sections start at indices 0 and 12288, leaving a declared 452-word hole that the loader's
back-to-back staging does not reproduce.

## The listing and symbol table

**Software expectation.** The listing is ASCII, one word per 24-character line: a blank, four hex index digits, a blank,
eighteen hex digits. Rebuilding each record from its line under the packing above gives 0 mismatches over 62521
records on 6.5.30 and 0 over 62532 on 6.5-base, with no index mismatch. Extracting a held image to the listing
format reproduces the shipped listing byte for byte in both releases.

The symbol table has 1100 rows of two fields, the second hexadecimal. The values are sorted ascending, 1025
distinct, spanning 0 to 62851 (6.5.30) or 62862 (6.5-base). All 1100 land on a record boundary of the loaded
image, none in the hole or past the end, so they are word indices in the container's own space. Only the
addresses are used; no name is reproduced.

## The MGRAS image is flat

**Software expectation.** `ge11_revB_HQ4.bin` has no container: 712704 bytes, 59392 records of 12 bytes. Of these, 54472
(6.5.30) and 54335 (6.5-base) have no pad bits set and are program words, exactly the count the MGRAS listing
covers; reconstruction from the listing gives 0 mismatches on both. The constant-bit map is identical to the
InfiniteReality one (same 24 constant-zero positions, no constant-one position). The three address-carrying
opcode values stand out against each image's own entry markers by 2.5 to 3.7 times, every other class by 0.5 to
1.7 times, and the jump predicate fitted on InfiniteReality alone selects 114 of 4040 address-carrying words at
an entry-marker rate of 0.842 (class rate 0.162), which is the check that the two families share the word.

**Software expectation** for the held 6.5-base file: the 5057 records that set pad bits are all the same value, the
unused-line fill word `0xbaadcafe` in all three 32-bit words (the fill word the register page lists as
`UCODE_FILL_WORD`), in two runs, records 17554 to 17663 and 54445 to 59391. They are the assembler's padding
after the program, not program words, which also explains the scattered constant-bit map. The 4920 of the
6.5.30 file follow from the same layout (inferred; that file is not held here).

**Unknown.** A 32-byte diagnostic form of the file. A trace of the loader's reads on a stock boot, or the
loader's disassembly, would settle it.

## What an implementation must assert

- A container whose region chain does not close on the file size is refused, as are a section body that runs
  past the declared stream, a stream with no zero-length terminator, and a first length field other than 44.
- Record width follows from the container's arithmetic (every section length and offset is a whole number of
  records); a file fitting no known width is refused.
- A word survives pack, unpack, listing and parse unchanged; a record with pad bits set is reported as not a
  program word.
- The push applies no transform: bytes reach the device in file order, four at a time. A model that swaps or
  repacks them is wrong.
- A zero address field is indistinguishable from none, so index 0 is not treated as a transfer destination
  without other evidence.

## Engines per board

**Established** by the board families' published descriptions. The Octane and Origin boards need the engine
count from the board record, because the loader takes the number of images from it.

| Board | Engines |
|---|---|
| direct-XIO SI, SI with texture | 1 |
| SSI, MXI (two engines, two raster engines) | 2, each run by HQ4 as a separate queue; the engines work independently and may finish at different times |
| Indigo2 MG10, MG11, MG14 | 1 (host-interface predecessor; context only) |
| Indigo2 MG21, MG24 | 2 (host-interface predecessor; do not import its host window or clock into HQ4) |

The Origin 200 row in the [captured values](../mgras/board-identity.md#captured-values) (an owner's `hinv` and
`gfxinfo` listing of one SI-with-texture board, MOT10 030-1241-002) prints GE11 revision B. That is one
observation of the revision byte and does not choose the direct-XIO board as a target.

## Diagnostic upload (software transaction)

**Software expectation** as what the IRIX 6.5.7 diagnostic loader does; it is not a board observation and not the OpenGL
path. The diagnostic fetches a GE image from local disk or a boot server, waits for the host-interface status
condition, enters GE diagnostic mode, selects the GE program-memory base and streams fixed-width three-word
records through the indirect data path. The file reader ends on an all-ones record. Read-back makes two passes
over alternating word positions, compares masked values, drains trailing read data, rewrites the first triple at
address zero, leaves diagnostic mode and restores the saved HQ and GIO configuration. The helper can also route
GE output back to the host interface (for read-back) or on to the raster engine, with an explicit
execution-control write in each case. Addresses, timing and instruction meanings are not given by this
transaction.

## Conflicts with the older reading in GE11.h

| Item | This page | GE11.h reading | Reading |
|---|---|---|---|
| Program word width | 72-bit words in 12-byte records (byte-exact, above) | program memory of 64K to 256K words of 64 bits | The measurement stands; the header figure has no stated source |
| Sharing work between two engines | published description: load balancing by the fill of each engine's command FIFO | alternating primitives, round robin | Not exclusive: balancing by fill alternates when fills are equal. HQ3 versus HQ4 may differ. No trace of either |
| Control block address | GE11.h puts a control block at `0x40000` to `0x40038` in HQ3 space | on HQ4, `0x040000` to `0x040030` holds the command and data FIFO thresholds (`0x040008` is the low-water mark) | **Software expectation** by the 6.5.30 IP30 download routine's stores: the block is not on the host bus at all. Its addresses (`0x40000`, `0x40010`, `0x40018`, `0x40038`) are values stored to the engine's own diagnostic address port, with the data to its data port: `0x058044` and `0x058040` for engine 0, `0x05804c` and `0x058048` for engine 1 on HQ4 (the Indigo2 pair is `0x050044` and `0x050040`). So do not model the GE11.h offsets at host addresses; they overlap the HQ4 threshold block only in number |
| Context slot size | `0x17c7` words on 6.5.22 | `0x1854` words in one 6.5.30 eviction trace | The slot size depends on the IRIX release |
