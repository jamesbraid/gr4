# Transfer mode register (XFRMODE, raster register 0x159)

The RE4 register that says how a host pixel transfer is packed: component type, pixel format, the bytes skipped at the
start and between rows, zoom, decimation, RGB order and the opaque flag. Also known as XFRMODE, `xfer_mode`, "transfer
mode word", register `0x159`, command word `0x00195904`. The value table is in [registers.toml](registers.toml); this
page says what each field is and what the shipped software puts in it.

Also searched as: XFRMODE, `xfer_mode`, `0x159`, `0x00195904`, transfer mode word, pixel transfer mode, `PixelCompType`, `glReadPixels` mode.

## Field layout

Grades: the member names and their order are **software expectation** from the PROM graphics library's default-state routine and
the diagnostics' set-up code (IRIX 6.5.7 source). The bit numbers of 3:0 to 16:14, 19, 20, 22 and 23 are **software expectation**
from the words the client library, the X server and the diagnostics write. Bits 17 and 18 are **inferred**.

| Bits | Name (source) | What it is |
| --- | --- | --- |
| 3:0 | `PixelCompType` | component type and size; 0 is one-byte unsigned |
| 7:4 | `PixelFormat` | pixel format (RGBA 8, RGB 7, and so on, enumerated in the register table) |
| 10:8 | `BeginSkipBytes` | bytes at the start of a row that are not pixel data |
| 13:11 | `BeginSkipBits` | the same in bits |
| 16:14 | `StrideSkipBytes` | pad bytes between rows. Three bits in every writer read, so bit 16 alone (`0x10000`) is a skip of 4 bytes |
| 17 | `UnpackLSBfirst` | pixel order within a word (inferred position; clear in every word software writes) |
| 18 | `EnableReadMask` | enable the transfer read mask (inferred position; see below) |
| 19 | `EnableZoom` | whole-number x zoom above 1 |
| 20 | `EnableDecimate` | step-form zoom (every other zoom except 1) |
| 21 | none | no member; never written by any software read |
| 22 | `RGBorder` | RGB order (0 is ABGR) |
| 23 | `BitMapOpaque` | opaque bit map; set for every pixel draw |

The diagnostic's register test reads the register back through a 21-bit mask (`0x1fffff`), which fits the 21 bits 20:0
the test can see (inferred; the bits above are writable by software but the test never checks them).

Why 17 and 18: the PROM graphics library's start-up sets `EnableReadMask` to 1 and every other flag to 0, listing the
flags in the order unpack, read mask, zoom, decimate, RGB order, opaque. The client library's default word has bit 18
set and bit 17 clear, and zoom and decimate are fixed at 19 and 20 by the client's zoom code, so read mask is bit 18
by value and unpack order is bit 17 by order (bit 21 would be the only other candidate, since no member is declared
for it). Inferred. What the board does with either bit is **unknown**, and would be settled by a programmed-I/O
transfer of a known two-pixel image with each of bits 17, 18 and 21 set alone.

## What glReadPixels sends

Read in `__glMgrDoReadPixels` (6.5.13f at 0x0da58880, 6.5.30m at 0x0d9688d0; same instruction sequence in both). The
routine rewrites the library's shadow of the transfer-mode word (context offset 0x9A2C): bits 3:0 from a per-context
type byte (offset 0x7BF8), bits 7:4 from the low nibble of the GL format enumerant (GL_RED 0x1903 gives 3, GL_RGBA
0x1908 gives 8), bits 10:8 cleared, bits 16:14 from a byte at context offset 0x7C1D masked with 7, and bit 18 cleared.
Bits 23 and 22 are left as the library default (opaque, ABGR). **Software expectation.**

So `0xc10080` is RGBA, one-byte components, no begin skip, a stride skip of 4 bytes, and `0xc10480` is the same with a
begin skip of 4. A GL client DMA read that splits a row into an 8-byte-aligned part and a remainder sends the first
form for the aligned part and the second for the remainder whose destination address ends in 4 (observed words, e.g.
1265 columns at destination offset `0xd68` then 15 columns at `0x212c`; destination `0xd68` ends in 0 and `0x212c` in
4). That **bits 10:8 carry the destination address modulo 8 of the part** is the reading that fits those words and the
field name; the code that writes the field back into the shadow, and the one that splits the row, were not found in
either build. **Inferred.** The byte at 0x7C1D (observed 4 for a row whose last part is one 4-byte pixel and 0 for a
multiple of 8) is likewise open.

Unknown: how the client derives bits 10:8 and 16:14 for a split read, would be settled by reads to destinations with
each low-three-bit value 1 to 7 and row lengths of each size modulo 8, recording the words.
