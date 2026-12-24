# Transfer mode register (XFRMODE, raster register 0x159)

The RE4 register that says how a host pixel transfer is packed: component type, pixel format, the bytes skipped at the
start and between rows, zoom, decimation, RGB order and the opaque flag. Also known as XFRMODE, `xfer_mode`, "transfer
mode word", register `0x159`, command word `0x00195904`. The value table is in [registers.toml](registers.toml); this
page says what each field is and what the shipped software puts in it.

Also searched as: XFRMODE, `xfer_mode`, `0x159`, `0x00195904`, transfer mode word, pixel transfer mode, `PixelCompType`, `glReadPixels` mode.

## Field layout

Grades: the member names and their order are **established** from the PROM graphics library's default-state routine and
the diagnostics' set-up code (IRIX 6.5.7 source). The bit numbers of 3:0 to 16:14, 19, 20, 22 and 23 are **established**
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

Two routines of the client write the word. Addresses are in the IP28GR432 `libGLcore.so` (SHA-256 prefix
`eca0027567a5ae88`).

- `__glMgrDoReadPixels` (0xda86564; the 6.5.13f build at 0x0da58880 and 6.5.30m at 0x0d9688d0 have the same
  sequence) sets defaults in the shadow word: bits 3:0 from the pixel descriptor's type code, bits 7:4 from the low
  nibble of the GL format (GL_RED 0x1903 gives 3, GL_RGBA 0x1908 gives 8), bits 10:8 cleared, bits 16:14 from a
  descriptor byte, bit 18 cleared. Bits 23 and 22 stay at the library default (opaque, ABGR). **Established.**
- `__glMgrRE4DMARd` (0xdae389c) then dispatches by type. Its integer-type path (0xdadff28 to 0xdae002c) rewrites both
  skip fields before it writes register `0x159`: **bits 10:8 = destination address mod 8** and **bits 16:14 = (host row
  stride - bytes in a row) mod 8**. It also writes the transfer size (`0x153`) and the block corners (`0x046`, `0x047`).
  **Established.** The float-type paths were not needed for this and are not described.

A split GL read at width 1280 (stride 5120 bytes) shows both: 1265 RGBA-byte columns at destination offset `0xd68`
send `0xc10080` (address mod 8 = 0, padding 60 mod 8 = 4), and the 15-column remainder at `0x212c` sends `0xc10480`
(address mod 8 = 4, padding 5060 mod 8 = 4), assuming the buffer is 8-byte aligned.

`__glMgrDoReadPixels` itself splits the row (**established**, same library, 0xda86a44 to 0xda86a94 and the second
pass from 0xda86df4). After clipping, a rectangle of width w below 42 is read once. From 42 up, the first piece is
24 * floor((w + 7) / 24) - 7 columns and the second is the rest, if any, read at x advanced by the first piece's
width. Both the DMA and the data-port reader are called this way. This gives the 1265 + 15 above, and the 41 + 7 and
41 + 23 of [the captured reads](../../software/opengl/client-pixel-read.md#what-the-captured-reads-sent). Why the
client splits there is **unknown**.
