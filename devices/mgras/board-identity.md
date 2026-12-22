# MGRAS board identity

Every IMPACT (MGRAS) board presents one HQ4 host widget. IRIX tells the
variants apart by reading a few identity and revision words in the board's
register window, then naming the board from their values. This page records
how those reads work and what the captured boards read back. The register
words are in [devices/mgras/registers.toml](registers.toml); the prose is here.

## Grades and sources

Most facts here come from the IRIX 6.5 kernel's graphics objects, which
show what the software expects a board to answer. That is a software
expectation, so each register fact about what a board answers is graded
inferred. A statement that only says what a routine does (which words it
reads, in what order, what it stores) is established as a reading of that
code, and says so. Owner captures
(`hinv` and `gfxinfo` output that owners posted) are observed third-party
output, also inferred. The Octane technical report and the SGI installation
guides are published documents and carry their own grades as cited.

Addresses are offsets from the start of the board's window on an Octane or
Origin. The word at 0x072488 is the same read as `BDVERS2` in
[registers.toml](registers.toml), which is 0x62488 from the board register base.
That places the register base 0x10000 into the window (inferred from the
kernel's window arithmetic, not measured); the size of the window is not
given by any held source (the Indigo2 kernel's attach routine maps 0x100000
bytes of its window). On an Indigo2 the register base is the window start, so the same words
sit 0x10000 lower (the Indigo2 kernel reads +0x62408 and +0x61308, as
[the kernel reading](readings/mgras.a-mgras_init.o.md) lists). Two names are
in use for the two version bytes: the comments in [MGRAS.h](MGRAS.h) and the
board-version struct call them `BDVERS0` (0x072408) and `BDVERS1` (0x072488),
and `registers.toml` names the same words `BDVERS1` and `BDVERS2`.

## The identity reads, in the order IRIX makes them

Steps 4 to 7 run only when the RE count is nonzero. Step 8 runs only when the
GE count is nonzero and the GE download verified. Step 9 runs only when the RE
count is nonzero. No captured board has an RE count of 0.

| Step | Access | Bits | Meaning | Grade |
| --- | --- | --- | --- | --- |
| 1 | 32-bit read, 0x000000 | 31:28 (Octane and Origin kernels); 15:8 (Indigo2 kernels) | HQ revision: 1 is rev A, 2 is rev B | inferred |
| 2 | 32-bit read, 0x072488, top byte | 1:0 | GE count | inferred |
| | | 6:5 | product ID | inferred |
| | | 4:2 | MGRAS revision | inferred |
| 3 | 32-bit read, 0x072408, top byte | per product, below | RE count, TRAM fields | inferred |
| | | 6:4 | RB revision (product 0; 7 on products 1 to 3) | inferred |
| 4 | byte read, 0x071308 | 7:4 | monitor ID (depends on the attached monitor) | inferred |
| 5 | byte read, 0x071708 | 2:0 | CMAP revision | inferred |
| | | 6:4 | RA revision | inferred |
| | | 7 | clear when a video option board is present | inferred |
| 6 | byte write 4 to 0x071c88, then 32-bit read 0x071d00 | 2:0 | PP1 revision (XMAP index 4) | inferred |
| 7 | one 64-bit write to 0x120400, then 32-bit read 0x02c578 | 7:4 | RE4 revision | inferred |
| 8 | GE program download, 13 microsecond wait, 32-bit reads 0x028000 then 0x028004 | low byte of 0x028004 | GE revision | inferred |
| 9 | byte write 0x1f to 0x072008, then 16-bit read 0x0720b0 | 7:6 | VC3 revision | inferred |

The value written in step 7 is not recorded in the source this was taken
from. The IDE diagnostic also tests bit 6 of 0x071708 as "video board not
installed" while step 5 reads bits 6:4 as the RA revision; the two cannot both
hold for a revision of 4 or more, and [the video page](video-sync.md#21-the-option-bit-and-what-it-selects)
records the conflict and the read that would settle it. Bits 3:0 of 0x071308 (the kernel; the diagnostic reads bits 2:0, see
revision codes), bit 3 of 0x071708 and bit 7 of 0x072488 are not read by the
kernel. The word at 0x000000 is the first read. On an Indigo2 it is the GIO
identification word and the kernel takes its revision byte (bits 15:8, value 1
for 0x00050190) as the HQ revision; the Octane build takes bits 31:28 of the
same word instead ([Indigo2 host start-up](../../software/kernel/indigo2-host-startup.md#board-revision)).
On an Octane or Origin that word is the crosstalk widget identification word,
whose generic layout has the revision in bits 31:28, the part in 27:12 and the
manufacturer in 11:1, and the generic layout puts that register at 0x000004,
not 0x000000. Which offset a 32-bit load of it takes on the board is unknown;
a capture of 32-bit reads at 0x00 and 0x04 from one board would settle it
([the widget page](../xtalk/README.md#register-map)).

The address 0x072408 also takes writes: it is the board configuration word
that the timing, genlock and pixel-clock code writes ([video-sync.md](video-sync.md#14-the-board-configuration-word-at-0x072408)).
The kernel's board initialisation calls the host-interface set-up, which writes
0x40 there, before it calls the identity gather (call order in
[the kernel reading](readings/mgras.a-mgras_init.o.md)), and the captured boards still report
different TRAM fields, so a read returns the strap bits, not the last write
(inferred; no read-after-write capture exists, and one on a board would
settle it).

Between steps the kernel waits on the HQ status word and the FIFO level,
which belong to the host interface, not to this page.

### Is `0x00050190` the GIO ID of every IMPACT board

For the Indigo2 (GIO64, HQ3) boards, yes as a software expectation: the 6.5.7 IRIX diagnostic's start-up reads the word at offset 0 as
one full 32-bit load (all byte lanes enabled) and compares it with `0x00050190` for every board it tests, Solid, High and Maximum IMPACT
alike. It has no per-product value, prints "GIO_ID read error" with the value it got on a mismatch, and records the word as the HQ3
revision. The bits that vary by product are in the board-version words, not here. For the Octane and Origin (HQ4, crosstalk)
boards the same diagnostic does not read the GIO ID at all: its HQ4 build skips the check and uses the crosstalk widget part number
`0xc003` and the widget revision instead (see [the host widget](../xtalk/README.md)). So the constant applies to GIO boards
only; no board read was made, so the grade stays a software expectation, not a measurement. The diagnostic's own check is full-word, so
it says nothing about narrow reads (next section).

### Narrow reads of the GIO ID word

Every shipped probe reads the ID word as one aligned 4-byte load (step 1 of [the probe](indigo2-second-board.md#probe-as-the-prom-and-the-kernel-make-it)), and the GIO specification says the
Product Identification Word must be read as a word, which keeps the read independent of the CPU's byte order (GIO Bus Specification version 1.1 (draft cover dated 7 April 1992; running headers 'GIO32 Specification 6 May 1992'), section 2.10.1, printed page 2-12, `docs/library/cache/graphics/indy/erikarn-sgi_indy_gio64.pdf` in the Origami repository;
**established** as what the specification says). It gives no rule for a byte or halfword read of that word, and its
byte-lane rules (sections 2.5 and 4.2.1) cover data transfers, not identification reads. So what a High IMPACT answers for
a read at base+0 to +3 of one byte or two (the right byte lane, the word replicated on every lane, or a bus error) is **unknown**, and
the same holds for Solid and Maximum IMPACT, which present the same word `0x00050190` in `MGRAS.h` and are told apart by the board-version
words, not by this one (the diagnostic checks the same constant for all of them; it carries no per-product value, which is the only
evidence that the three answer alike, and it concerns full-word reads only) No shipped software performs a narrow read, so nothing depends on it. The OpenBSD GIO probe, which does try halfword and byte reads at `+2` and `+3`, records that GIO devices with a 32-bit ID "do not like" them and accepts the device on the word read alone when bit 7 of the product code is set (OpenBSD `sys/arch/sgi/gio/gio.c`, `gio_id`, commit of 2012-05-10); that is the public driver's observation of GIO boards in general, not a report about an IMPACT, and the driver's IMPACT attach requires bit 7 set. Bit 7 is the specification's "all bits valid" flag (section 2.10.2, printed p. 2-13): clear means nothing is driven above bit 7. IMPACT's `0x90` has it set. A word read at `+4` is a different question, and [the host-bus section](../../software/kernel/indigo2-host-startup.md#slot-width-endian-mode-and-byte-lanes-on-the-host-bus) says why it has no known answer. **What would settle it:** a bus
analyser or a narrow load from a real board's base; an emulator should answer a word read as above and make a narrow read
observable instead of choosing a lane.

## Product ID and what it decides

Let `t` be the top byte of the word at 0x072408. Inferred from the kernel
object:

| Product | RE count | TRAM fields | Notes |
| --- | --- | --- | --- |
| 0 | 2, or 1 when bits 6:4 of `t` are 3 or 7 | path 0 is `1 << (t & 3)`; path 1 is `1 << ((t >> 2) & 3)` with two REs | Seen only on an Indigo2 (GIO) board |
| 1 | 1 | all 0 | RB revision 7 |
| 2 or 3 | equal to the GE count | per path: 0 if its field is 3, else 4 | Kernel handles 2 and 3 identically |

Captured boards print product 2 when they have one GE (the texture-option
SI and ESI boards) and product 3 when they have two GEs (MXI, EMXI, ESSI). All
three two-GE captures print 3. Whether every two-GE board reports 3 is
inferred from those captures.

Product 1 has one RE and no TRAM, which is the count of a plain Solid
IMPACT. No capture of a plain SI has been decoded, so whether a plain SI
reports 1 or 2 is unknown; a plain SI's `gfxinfo -v` would settle it. The
routine's product 1 branch is only its "one engine, no second board" path: no
check found in it names the board Solid IMPACT. The comment at the top of
[MGRAS.h](MGRAS.h) lists strap values for an Indigo2 Solid board with product
field 1 (0x21 in the product word); they are that comment's reading of the
kernel's and PROM's constants, not a capture, so a Solid board's value of 1
stays inferred.

The kernel can override the hardware counts with options that replace the
GE count, the RE count or the GE download result. A captured count is therefore
the software's view, not always the board's.

## Monitor ID

Bits 7:4 of the byte at 0x071308 are the monitor ID. It depends on the
attached monitor, not the board. The kernel reads it when it picks a default
timing, and again on each OpenGL context query. Value 0 means no monitor
identified. Every captured Origin board and the two later Octane captures (the
R12000 EMXI and the ESSI) printed 0xf, which the IRIX tools show as an unknown
monitor assumed to be 19 inches; the 1997 to 1999 MXI posts printed 0x1 or
0xb, and the Indigo2 capture 0x1. Whether 0xf is what a board reports with no
monitor attached is unknown; a `gfxinfo -v` from a board with no monitor
connected would settle it.

## Revision codes

The kernel prints revisions as letters, with these codes (inferred):

- HQ: 1 is A, 2 is B.
- CMAP: 0 is A; otherwise the letter at ASCII value + 0x42, so B is skipped: 1 is C, 2 is D, 3 is E, 4 is F.
- RE4, PP1, VC3: 0 is A, then consecutive letters.
- GE: a value of 2 is GE11 rev B; 3 or more is the GE12 line, with 3 as rev A.
- A failed GE download makes the kernel store 0xff in the GE revision field.
- The IDE diagnostic's CMAP check reads bits 2:0 of `0x071308` and of
  `0x071708` as CMAP revisions. A value below 2 in either is an error (its text
  says "revisions mismatch", but it compares each byte against the lowest
  accepted revision and never one against the other). Values of 5 and up warn.
  This is **established** as the diagnostic's own checks, a software
  expectation of a working board. The kernel does not read bits 2:0 of
  `0x071308`.

## Octane and Origin attachment

The board's serial-number record names the variant. Octane dumps show one
record and one XIO location per board, whatever its width. The record
names, with the parts they were captured on (read from the owners' dumps; the
variant each implies is established for the boards shown, see below):

| Board | Record | Part and revision | Widget |
| --- | --- | --- | --- |
| MXI | GM20 | 030-0957-003 rev N, R, G | 12 |
| EMXI | MOT20 | 030-1240-003 rev G | 12 |
| ESI | MOT10 | 030-1241-002 rev J | 11 |
| ESI, ESI | MOT10, MOT10 | 030-1241-002 revs K and J | 12 and 10 |

Source pages for these rows (owner `hinv` dumps): Nekonomicon forum threads 16972, 16728361 and 16719393 (the three MXI revisions),
12262 (EMXI rev G, also in the cached Bukosek Octane page) and 16726610 (the two ESI boards); the single ESI rev J on widget 11 is
in the cached Bukosek Octane page; an ESSI is described but its record not shown in irixnet forum thread 4549. These dumps put
one `/hw/node/xtalk/N` location and one serial-number record on each IMPACT board whatever its width, so the double-slot MXI and
EMXI present one widget and the slot they cover carries no second one (**established** for those two, **inferred** for SSI and ESSI,
which share the GM20 and MOT20 boards).

Plain SI, SI with texture and SSI, ESSI are inferred from the same
records: GM10 for SI and SI with texture (030-0938), GM20 for SSI, MOT20 for
ESSI. Plain SI rev U is approximated. The three Origin captures show a GM10
record line (the Origin 2000 SI with texture) and MOT10 record lines (the
Origin 200 and the Origin 2000 ESI), so Origin boards carry a record too, with
the Octane naming.

The part number does not decide the variant. The same MOT10 part 030-1241-002
is a GE11 SI with texture at rev H in one capture and a GE12 ESI with texture
at rev F in another. The ASIC revisions decide.

A double-slot board (MXI, EMXI) presents one widget, so the second slot it
covers has no widget of its own. Inferred for SSI and ESSI. On the Octane
PCI module the rear quadrants A, B, C and D carry widgets 12, 11, 9 and 10
(OCTANE PCI Module Installation Guide 007-3547-001, printed page 67,
Figure 3-1, as cited by the source).

## Captured values

Decoded from owner output. Each row is one board's identity words as IRIX
printed them (inferred). Blank cells were not printed.

| Board | Product | MGRAS | HQ | GE | RE4 | PP1 | VC3 | CMAP | TRAMs | Monitor | Source |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Origin 2000, SI with texture, GM10 030-0938-003 rev U | 2 | 1 | B | GE11 B | C | A | A | E | 4 | 0xf | owner forum page, `hinv -vm` and `gfxinfo -v` |
| Origin 200, SI with texture, MOT10 030-1241-002 rev H | 2 | 1 | B | GE11 B | C | A | A | E | 4 | 0xf | Usenet `<1123184831.096208.266500@f14g2000cwb.googlegroups.com>`, comp.sys.sgi.marketplace, 4 August 2005 |
| Origin 2000, ESI with texture, MOT10 030-1241-002 rev F, IRIX 6.5.18 | 2 | 4 | B | GE12 A | C | E | A | E | 4 | 0xf | Nekonomicon thread 17194 |
| Octane, MXI (IRIX 6.4) | 3 | 1 | B | GE11 B | C | A | A | E | 4 | 0x1 or 0xb | Usenet posts 1997 to 1999 |
| Octane R12000, two GEs, IRIX 6.5.6 (EMXI by its naming rule) | 3 | 4 | B | GE12 A | C | H | A | F | 4 | 0xf | Usenet `<8nbvii$amh$1@nnrp1.deja.com>`, comp.sys.sgi.graphics, 15 August 2000 |
| Octane, ESSI (owner's words), IRIX 6.5.21f | 3 | 4 | B | GE12 A | C | H | A | F | 0 | 0xf | Usenet `<bqfo2p$35k$1@news.mie>`, comp.sys.sgi.apps, 1 December 2003 |
| Indigo2 IMPACT (GIO), product 0 | 0 | 3 | A | GE11 B | A | A | A | D | 1 | 0x1 | Indigo2 IMPACT Channel Option Installation Guide 007-3313-001, printed page 61, `gfxinfo -v` |

For the two SI-with-texture boards the top byte of 0x072488 is 0x45 (product 2,
MGRAS revision 1, one GE). The ESI-with-texture board reads MGRAS revision 4
there, GE revision 3 at 0x028004, and XMAP index 4 reads 4.

## Other software that reads or probes the identity

- **The Octane diagnostic's graphics test.** The IRIX 6.5.7 IDE field script for IP30 runs the graphics test on ports 9, 10,
  11 and 12 in that order, announces each as "Graphics in XIO slot N" and keeps results for at most two heads (its comment:
  "Assumes only 2 heads"), taking a port as present when selecting it succeeds. Software expectation for which widget numbers a
  graphics board can have on an Octane; the table above shows the boards the owners' dumps put on 10, 11 and 12.
- **The public Linux IMPACTSR driver for Octane.** Reported to call `0x072488` and `0x072408` board-version bytes 1 and 0 and to
  decode only the GE count, from byte 1 (an out-of-tree driver posted to the linux-mips list; not re-read for this page).
  IRIX decodes more of both, per the table in [the identity reads](#the-identity-reads-in-the-order-irix-makes-them).
- **Where the two-engine check lives.** The TRAM mismatch message is logged by `MgrasGatherInfo` under the conditions on
  [two-engine boards](two-re.md#texture-path-counts-save-restore-and-passes-on-mxi-and-emxi); with one RE and one GE no check runs.
- **No register map exists in the published material.** Library searches for a published register map of `0x072408`,
  `0x072488` and the TRAM register at `0x071708` found nothing in the technical reports, the IRIX manuals and the mirrors held.
  The unread bits, TRAM bits 1:0 and 3:2 and the side effect of reading `0x028000` need a board read (see the open questions).

## The GL_RENDERER and GL_VERSION text

IRIX GL names an IMPACT board from the same identity bytes, so the renderer
string is a function of the product ID, GE count, RE count and TRAM fields
above. Each fact below is a software expectation read from the shipped
`libGLcore.so`: it shows the text the library builds, not what the board is.
The builder sites and format strings are established (read in the code); the
per-product rows and the 6.5-base store sites are inferred. Sources: the IRIX 6.5 base and
6.5.30 libraries under `usr/gfx/arch/` (`IP30GR5`, `IP27GR5`, `IP28GR4`,
`IP22GR4`). The 6.5.22 overlay is not in the media set read; 6.5.30 is the
later of the two that were.

**Where.** `GetBoardInfo` formats the string: 0xd94c594 in the 6.5.30
`IP30GR5` (and `IP27GR5`) library, 0xda5bd04 in all four 6.5 base libraries.
It issues the get-board-information request (ioctl 102 on the graphics
descriptor, 204-byte reply) and takes the reply's name field. It tests the
name with `strcmp` against "IMPACT" (string 0xdac5bec, call at 0xd94c788),
"IMPACTSR" (0xdac5c08, call at 0xd94c7dc) and "IMPACTPC" (call at 0xd94c834); the three paths and the no-match path all call `sprintf` with the
format `%s/%d/%d/%d` and the literal "IMPACT" (calls at 0xd94c7c0, 0xd94c818,
0xd94c870 and 0xd94c8ac), so the text always starts `IMPACT/`. The result goes
into the context's text buffer at +0x7b50, and the context's renderer
pointer (+0xdf8) is set to that buffer at 0xd94fd90 in the 6.5.30 library, but
only when bit 0 of context +0xa8 is clear.
The 6.5 base libraries were checked for the format string and the call
site only, not store by store. `GL_VERSION` has no board input: the context carries the
constant `1.1 Irix 6.5` on every IMPACT library read (6.5.30 string at
0xdacdcdc, stored by the context reset routine at 0xda2d528; 0xdbd0f6c in the
6.5 base library).

**Inputs.** The three numbers are reply bytes 43, 44 and 45:

| Byte | Meaning | Filled by (6.5.30 `mgras.a`, `mgras_init.o` `MgrasGatherInfo` 0xbbc) |
| --- | --- | --- |
| 43 | GE count | bits 1:0 of the top byte of the word at 0x072488 (store at 0xce8); the kernel option `mgras_numge` overrides it with a single digit (0xd1c) |
| 44 | RE count | product 1: 1. Products 2 and 3: the GE count. Product 0: 2, or 1 when bits 6:4 of the 0x072408 top byte are 3 or 7. The option `mgras_numre` overrides it (0xdb8) |
| 45 | TRAM count on the first RE path | product 1: 0. Products 2 and 3: 4, or 0 when that path's field of the 0x072408 top byte is 3 (0xd78). Product 0: `1 << (t & 3)` |

The product ID, the 0x072488 and 0x072408 reads and the per-product RE and TRAM
rules are the ones tabulated above, so no new hardware fact comes from the
library; the new fact is that the three counts are printed. Two software
switches change the text: when byte 45 is 1 the library clears it if the
environment variable `USE_SOFT_TEXTURE` is set (0xd94c6e8 to 0xd94c700), and
the two kernel options above replace byte 43 or 44.

**Strings per product** (derived from the rules above; not a capture of GL
output):

| Board (product) | GL_RENDERER | GL_VERSION |
| --- | --- | --- |
| Solid IMPACT (1) | `IMPACT/<ge>/1/0` | `1.1 Irix 6.5` |
| SI or ESI with texture, one GE (2) | `IMPACT/1/1/4` | `1.1 Irix 6.5` |
| MXI or EMXI, two GEs (3) | `IMPACT/2/2/4` | `1.1 Irix 6.5` |
| ESSI-class, two GEs, no TRAM (3) | `IMPACT/2/2/0` | `1.1 Irix 6.5` |
| Indigo2 IMPACT (0) | `IMPACT/<ge>/<1 or 2>/<1, 2, 4 or 8>` | `1.1 Irix 6.5` |

A product 1 board with two GEs would print `IMPACT/2/1/0`. A consumer that
matches the first 11 characters against `IMPACT/2/1/` and `IMPACT/1/1/` (the
Discreet programs do) therefore accepts every board with one RE: an SI or ESI
with texture (`IMPACT/1/1/4`), a product 1 board (`IMPACT/1/1/0`) and the
two-GE product 1 case; only the two-RE boards (`IMPACT/2/2/n`) fall outside it.
No capture shows a product 1 board, so its row is derived only.

## Where the identity words go and what IRIX prints

Evidence for this section is the disassembly of the shipped 6.5.30 IP27 graphics kernel archive (`mgras_init.o`,
`mgras.o`), `hinv` and `gfxinit` (`gfxinfo` is a link to it on the media; the SI root disk has only `gfxinit`).
Call chain: `mgras_earlyinit` calls `mgrasInitBoard` per board, which calls `MgrasGatherInfo` to fill the board
record; `mgras_attach` later reads the serial-number chip through `nic_hq4_vertex_info` and calls
`MgrasInitBoardGfx`, which registers the inventory entry. **Established** (call graph from the objects' relocations).

### Board record

`gfxinfo` reads the record back at the offsets `MgrasGatherInfo` writes. **Established.**

| Record offset | Content | Filled by step |
| --- | --- | --- |
| `+0x28` | product ID | 2 |
| `+0x29` | monitor ID (also rewritten by `MgrasGatherDynamicInfo`, below) | 4 |
| `+0x2b`, `+0x2c` | GE count, RE count | 2, 3 |
| `+0x2d`, `+0x2e` | TRAM count, path 0 | 3 |
| `+0x2f` | TRAM count, path 1 | 3 |
| `+0x31`, `+0x32` | MGRAS revision, RA revision | 2, 5 |
| `+0x33`, `+0x34` | second-RE flag, RB revision | 3 |
| `+0x35` | video option board present when set | 5 |
| `+0x37`, `+0x38` | HQ revision, GE revision | 1, 8 |
| `+0x39`, `+0x3b`, `+0x3c`, `+0x3d` | RE4, PP1, VC3, CMAP revisions | 7, 6, 9, 5 |
| `+0x3f` | memory-controller or Heart revision text, products 0 and 1 / 2 and 3 | |
| `+0x49` | when neither 0 nor `0xff`, supplies the monitor ID instead of the register (what sets it was not traced) | |

Steps 4 to 7 sit behind one branch (`mgras_init.o` `0x2868`) that skips all four when the RE count is 0, leaving
their fields zero; no board here has an RE count of 0, only the `mgras_numre` option can produce it. Steps 1 to 8
are `MgrasGatherInfo` (`mgras_init.o` `0x265c`-`0x2b50`); step 9 follows the raster back-end initialisation in
`mgras.o` (`0x4f90`). A HQ revision of 1 logs a warning that a prototype rev-A HQ4 was found and carries on.
**Established.**

### The monitor ID read and the default timing

`MgrasGatherInfo` reads `0x071308` as one byte (`lbu` at `0x28c4`, base set to aperture plus `0x70000` at `0x2770`),
shifts right 4, masks `0xf` and stores it at `+0x29`; bits 3:0 are not read by it. `MgrasGatherDynamicInfo`
(`0x2b50`, run on each OpenGL context query) copies `+0x49` into `+0x29` when `+0x49` is neither 0 nor `0xff`, and
otherwise waits for the FIFO level and re-reads `0x071308` with the same decode (`0x2c00`). **Established.**

`mgrasInitBoard` picks the default timing by walking `mgras_default_timing` in `mgras_timing.o` (18 pairs of 32-bit
words at `.data` offset 0, file offset `0x4d8`; the count is in `.sdata` at file offset `0x1f18`; loop at
`mgras_init.o` `0x2508`) and comparing each type with `+0x29`. Types `0x01`, `0x09` and `0x0b` select record 1
(1280x1024 at 72 Hz); `0x82` selects 2 and `0x83` selects 3; every other listed type, `0x0f` and 0 included, selects
record 0, the stock 1280x1024 60 Hz timing. **Established** from the bytes. A 4-bit field cannot reach `0x82` or
`0x83`, so only `+0x49` could choose records 2 and 3. The X server's default timing file depends on `+0x29` only
through `0x82` and `0x83` (see [display timing](../../software/kernel/display-timing.md)), so `0xf` and 0 lead it to
the same 1280x1024 60 Hz file; **inferred** for the server, whose record is not traced back to the kernel's.

### Kernel options that override the hardware

Three option names sit in the read-only data of `mgras_init.o`: `mgras_numge` replaces the GE count,
`mgras_numre` replaces the RE count (below 2 it also clears the second-RE flag) and `mgras_noge11bin` skips the GE
download and reports it verified. **Established.** A guest with one of them set prints a name the hardware does
not justify.

### The GE revision read and what a failed download looks like

`MgrasDownloadGE11Ucode` loads the GE program into up to two GEs, reads each back through `0x05822c` and `0x058230`
and returns the number of GE passes that mismatched. **Established.** `MgrasGatherInfo` then leaves `+0x38` at 0
when the GE count is 0; when the download returns 0 it waits 13 microseconds, stores the 32-bit read of `0x028000`
and, in the branch delay slot, replaces it with the low byte of the read of `0x028004`; when the download returns
nonzero it stores `0xff`. The 6.5-base object does the same. **Established.** A failed download therefore makes
`hinv` print an E-series name (`0xff` is at least 3) and `gfxinfo` print `GE12 rev =` (`0xff + 0x3e` truncated to
a byte). **Inferred** from the two routines; not observed.

### The inventory word and the `hinv` name

`MgrasInitBoardGfx` registers inventory class 7, type `0xf`, controller 0, the board's unit number and a state
word, the same in the 6.5-base and 6.5.30 objects. **Established.**

```
state = TRAM(+0x2d) | RE(+0x2c) << 8 | GE(+0x2b) << 16
      | (GE revision(+0x38) < 3 ? 0x01000000 : 0x02000000)
```

`hinv` dispatches graphics type `0xf` to its MGRAS case (`0x10005524` in the 6.5.30 binary), prints
`Graphics board: ` and names the board from the marker `state & 0xff000000`. **Established.**

| GE | RE | TRAM | Marker `0x01000000` | Marker `0x02000000` | Marker 0 |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | 0 | `SI` | `ESI` | `Solid Impact` |
| 1 | 1 | nonzero | `SI with texture option` | `ESI with texture option` | `High Impact` |
| 2 | 2 | 0 | `SSI` | `ESSI` | `Super Solid Impact` |
| 2 | 2 | nonzero | `MXI` | `EMXI` | `Maximum Impact` |
| 2 | 1 | nonzero | `High-AA Impact` | `High-AA Impact` | `High-AA Impact` |
| any other | | | `Impact` | `Impact` | `Impact` |

Any other marker prints no name after the prefix. With marker 0 and a TRAM count of 3 or more `/TRAM option card` is
appended. The 6.5-base and 6.5.30 kernels always set bit 24 or 25, so the marker-0 names are unreachable from them;
they belong to inventory words other kernels produced (**inferred**). The 6.5-base `hinv` has the same name set
(**established**). `hinv -v` adds nothing for this board: the case tests no verbose flag and ends by writing a
newline (the two newline paths at `0x10005820` are the threaded and inline `putc` paths). The `MOT10 Board: ...
part ...` line in `hinv -vm` comes from the serial-number chip, not from this record. **Established.**

### What `gfxinfo` prints

`gfxinit`, run as `gfxinfo`, prints the board record (routine at `0x10009bec` in the 6.5.30 binary). The first line
is `Graphics board N is "IMPACTSR" graphics.`, a literal the kernel copies into the record. **Established.**

| Printed | Record | Encoding |
| --- | --- | --- |
| `Product ID 0x%x` | `+0x28` | hexadecimal |
| `%d GE%s`, `%d RE%s`, `%d TRAM%s` | `+0x2b`, `+0x2c`, `+0x2d` | plural `s` unless the value is 1 (`0 TRAMs`) |
| `MGRAS revision %d, RA revision %d` | `+0x31`, `+0x32` | decimal |
| `, RB revision %d` | `+0x34` | only when `+0x33` is set |
| `HQ rev %c` | `+0x37` | value + `0x40`: 1 is A, 2 is B |
| `GE12 rev %c` or `GE11 rev %c` | `+0x38` | at least 3: `GE12`, value + `0x3e` (3 is A); otherwise `GE11`, value + `0x40` (2 is B) |
| `RE4 rev %c`, `PP1 rev %c`, `VC3 rev %c` | `+0x39`, `+0x3b`, `+0x3c` | value + `0x41`: 0 is A |
| `CMAP rev %c` | `+0x3d` | 0 is A; otherwise value + `0x42` (1 is C, 3 is E) |
| `MC rev %s` | `+0x3f` | products 0 and 1 only (the Indigo2 memory controller) |
| `... monitor (id 0x%x)` | `+0x29` | 0 prints `unidentified`; `0xf` prints `unknown, assuming 19"` |
| `Video board present` | `+0x35` | when set |

For products 2 and 3, `gfxinfo` prints `, Heart rev %c` from `+0x3f` in place of `MC rev`, unless a platform value
it looks up first equals 3, in which case it prints only the line end. **Established.** Heart is the Octane system
ASIC; the three Origin captures print no Heart line, so the Origin takes the second path (**inferred**). That
`gfxinit` chooses its behaviour from the name it is run under is **inferred** from the media shipping the link.

### How the IP30 PROM names the board

The stock 6.5.30 IP30 PROM fills its board record from the registers in the identity table above except the GE
revision, which it takes from the board's serial-number record: `Name:MOT` gives 3, `Name:GM` gives 1, and no
readable record gives `0xff`. Its name routine prints the E-series name for 3 or more, so a board with no readable
record prints as E-series. **Established** from the PROM's disassembly (gather routine `0x9fc3b3d0`-`0x9fc3b74c`,
name routine `0x9fc3a81c`). The PROM's name strings are `SI`, `SSI`, `MXI`, `SI with texture option` and the long
names `Solid Impact`, `High Impact` and the rest; the `E` prefix is built at run time. The IO6 PROM 6.156 image
carries the strings `Solid Impact`, `High Impact`, `High-AA Impact`, `Maximum Impact`, `Unknown Impact` and
`SGI-Unknown Impact`; the routine that chooses among them was not read (unknown; settled by reading that PROM routine's use of the board identity word). No owner capture of a PROM-level `hinv`
for any SI-family board is held.

### Board serial-number records on Origin

Real Origin boards carry a serial-number record: the three Origin captures show a GM10 line (Origin 2000 SI with texture)
or a MOT10 line (Origin 200 and Origin 2000 ESI) in `hinv -vm`. Part number by
variant: GM10 for SI and SI with texture (`030-0938`; **established** for SI with texture by the Origin 2000
capture, **inferred** for plain SI), GM20 for SSI and MXI (`030-0957`), MOT10 for ESI and ESI with texture
(`030-1241`) and MOT20 for ESSI and EMXI (`030-1240`). The last three families are **established** by the Octane
dumps for the boards they show (MXI, ESI, EMXI); SSI and ESSI are **inferred** from them. GM10 revision U for a
plain SI is an approximation.

### The register values the captures imply

Read back through the tables above, the two SI-with-texture captures give: `0x072488` top byte bits 6:5 = 2, bits
4:2 = 1, bits 1:0 = 1; `0x071708` bits 2:0 = 3, bits 6:4 = 0, bit 7 = 1; `0x000000` bits 31:28 = 2;
`0x028004` low byte = 2; `0x02c578` bits 7:4 = 2; XMAP index 4 bits 2:0 = 0; VC3 register `0x1f` bits 7:6 = 0.
The ESI-with-texture board differs in `0x072488` bits 4:2 = 4, `0x028004` low byte = 3 and XMAP index 4 bits 2:0 = 4.
**Established** as what those boards' owners' `gfxinfo` text implies through the decode above, not as register
reads. The three two-GE captures all print product ID 3, so a two-GE board reports 3, not 2, for those boards;
that every MXI, EMXI and ESSI does is **inferred**. The later E-series two-GE boards print PP1 rev H and CMAP rev F
where the ESI-with-texture capture prints E and E: revisions vary between production runs, so a descriptor can
match one published board, not all. The Octane owner's page lists `030-1241` as the ESI board, which the rev H
capture (a GE11 SI with texture) contradicts: the ASIC revisions decide the variant, not the part number.

## Open questions

- The product ID, MGRAS revision and ASIC revisions of a plain SI. Settled by
  `gfxinfo -v` from one plain SI board on IRIX.
- The product ID and ASIC revisions of an SSI, MXI, ESSI or EMXI board that is
  not one of the captures above. The two-GE captures all print 3.
- The PP1 index-4 value on E-series boards. Captures read 4 there, but a
  reading of the IRIX Octane diagnostic's XMAP test accepts only 0 or 1.
  Either the test branches on board type, its reading is wrong, or the field
  is not that register. Settled by running the Octane XMAP test on an E-series board, or
  reading `gfxinfo -v` from one.
- Bits 1:0 and 3:2 of 0x072408 on a board with TRAM. IRIX 6.5 maps 0, 1 and 2
  to four TRAMs, so only a register read on hardware can show them.
- Whether a read of 0x028000 has any effect on hardware. Only a read on a
  real board can settle it.
- Which GE program a GE12 board loads. Not needed for identity; `gfxinit` carries only GE11 file names. Settled by
  reading `gfxinit`'s program selection.
- Whether the IO6 PROM names variants differently from the kernel. Settled by reading the IO6 PROM routine that
  uses the `... Impact` strings, or an owner's PROM `hinv`.
- Whether an Origin board's serial-number record carries the SSI, ESSI, MXI
  and EMXI names as well. The Origin captures show GM10 and MOT10 only, the
  same names the Octane dumps use; an Origin owner's `hinv -vm` with a
  two-engine board would settle it.
