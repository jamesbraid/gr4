# IMPACT microcode files: names, hashes, formats and the load sequence

What a driver that loads IRIX's microcode from the user's own media needs: the file names and which board takes which, their hashes, the byte layout of each file, and the host load sequence with the addresses of each step in the shipped loader and kernel. The narrative order, waits and unknowns are in [microcode-download.md](../kernel/microcode-download.md); this page adds the tables, the file formats and the loader record that the narrative lacks. What the loaded programs do with tokens is in [geometry-tokens.md](../../devices/ge11/geometry-tokens.md).

## Sources and grades

- **Files.** The June 1998 IRIX 6.5 base set (the `root/usr/gfx/ucode/` tree of this workspace) for every hash below. The 6.5.22 and 6.5.30 overlays are held here only as `gfxinit` and `mgras.a`, so their microcode files are not re-hashed (see [Files and releases](#files-and-releases)).
- **Loader.** `gfxinit` of 6.5.30 (SHA-256 `add7430a5ae4cc7f5eda546d9288e9505a32a8cabdafa37dec27e85d903a9c4a`, not stripped), routine `mgras_init` at `0x10009290`. The 6.5.22 build (`dd11658e213b9552cd994c63f39bb9c61420281175f530abacfa68654e18dd9f`) is held but was not re-read for this page; its request constants and order are recorded in the narrative page. The base-set `gfxinit` is not in this workspace's `root/`; the addresses the narrative page gives for it were read earlier and are not re-read here.
- **Kernel.** `mgras_init.o` and `mgras.o` from the 6.5.0 Indigo2 `mgras.a` (SHA-256 of the archive `38b49485dc9faf441e362e22385ac6c4dbdf751dafc5d497d58dc1c456f4477f`; members `mgras_init.o` `8369b6d4a250d395123793a8dd339bfa0f158caa32cbf218fdb76a904725c9d7`, `mgras.o` `f298c8e2e1fb9913ecd3461f83243a0d17f92b1d7a180efc85aed5a32151b2af`) and from the 6.5.30 Octane `mgras.a` (`32a535dc595727594b6ddf50897d87fced83202f5f78d271d22d97ab330f4614`; members `mgras_init.o` `ceb56765bf16465405bb0d876ad62cfb98b22cf2f83357ad61293c179084a874`, `mgras.o` `af04a6bac1c408a0f82a4779d2b591b4d2f007c11912fabb2ed888a313de4758`). Addresses are text offsets inside the member.
- **No IRIX source was opened for this page.** Every row is a reading of the shipped files or objects, disassembled with the MIPS binutils of the workspace toolchain image and, for the file layouts, parsed with a script that checks the offsets against the file sizes.

Grades. The workspace legend ([AGENTS.md](../../AGENTS.md#7-published-documents)) maps onto the six ratings of the QEMU manual-page format like this: a fact read from a shipped binary is a **software expectation** (what the software does, not what the board does); a reasoned step is **inferred**; **unknown** stays unknown. Nothing here is **established** in the QEMU sense (no hardware reference), **observed** (no capture) or an **approximation**. Where the registers file still says `established` for such a fact, it means read from a binary.

## Files and releases

`gfxinit` builds three paths per board from the product, the engine counts and the geometry-engine revision (table in the [narrative page](../kernel/microcode-download.md#which-file-established)) and loads two of them. The names are string constants in the loader's `.rodata`; virtual address = `0x10000000` + file offset.

| Board | GE11 image | HQ image | HQ listing | Name addresses in `gfxinit` 6.5.30 (GE, HQ, listing) |
|---|---|---|---|---|
| first generation, or two engines with one raster engine | `ge11.bin` | `hq3.bin` | `MGRAS/hq3.u` | `0x10020df8`, `0x10027bf4` (`.srdata`), `0x10020e08` |
| geometry-engine revision 2 or more | `ge11_revB.bin` | `hq3_revB.bin` | `MGRAS/hq3_revB.u` | `0x10020d80`, `0x10020d90`, `0x10020da0` |
| product 2 or 3 (every Octane and Origin board) | `ge11_revB_HQ4.bin` | `hq3_revB_HQ4.bin` | `MGRAS/hq3_revB_HQ4.u` | `0x10020e48`, `0x10020e60`, `0x10020e78` |
| any of the above with `chkconfig impact_trace` on and the dump program present | name with `_DB` before the suffix | same | same | `0x10020e18`, `0x10020e28`, `0x10020e38`; `0x10020db8`, `0x10020dd0`, `0x10020de0`; `0x10020e90`, `0x10020ea8`, `0x10020ec0` |

**No other engine image is loaded.** The IMPACT raster engine, texture engine and pixel processors take no microcode: the only names in `mgras_init` are the twelve above (`gfxinit` 6.5.30, `.rodata` `0x10020d80` to `0x10020ee0`), and the kernel's `MgrasDownload` (6.5.0 `mgras.o` `0x215c`) accepts only record kinds 3 (host interface, `0x22a0`) and 11 (geometry engine, `0x2254`); any other kind logs an error and returns 22 (`0x2214` to `0x2228`). Software expectation. The Odyssey and KONA names in the same `gfxinit` (`xform.bin` and others) belong to other boards.

### Loaded files (base set, hashes)

| File | Bytes | SHA-256 |
|---|---:|---|
| `ge11.bin` | 712704 | `ee39f7147c4f4aff2023af426d42f48ba8b6293e8da3480adfa956705a70ea35` |
| `ge11_DB.bin` | 712704 | `6cd8a74312fa4bf1eb3e07beb58498d3f04e77032caa8408f7594a1f8d79b80f` |
| `ge11_revB.bin` | 712704 | `b0fb0b6252f3f87bf90bbd2f2e4e980fad6dc808c984d2b1c85ab73e61e1514b` |
| `ge11_revB_DB.bin` | 712704 | `6fee9e7287d70856cda97564b85f7a1577047f6ba098c79b520ad1189bb34ece` |
| `ge11_revB_HQ4.bin` | 712704 | `ff465fb459d477bc81d135a72725522d3e7e0369a2fd1afe43311e6f6b0a8fb2` |
| `ge11_revB_HQ4_DB.bin` | 712704 | `235b6c1b5a5d5a3bdeaecf846bbfe1d2ef3f160210f056f333411dccfe476f28` |
| `hq3.bin` | 20480 | `08ea32fc53d274446fcc7db3bbbd983d128727eef53d1e52a230883ebc88a09f` |
| `hq3_DB.bin` | 20480 | `e49658af694baeefe2aa85987924a38cfae01a5fd5f5facc5401321f00d1136c` |
| `hq3_revB.bin` | 20480 | `9108669895aa8793e42abc92d17e7db9d544d0aa51ec6541dd0e324bbdb88f09` |
| `hq3_revB_DB.bin` | 20480 | `780dd065275f376602816cb3f51f40f327bd6356a3de750379ed12f36dc272f2` |
| `hq3_revB_HQ4.bin` | 20480 | `2c73fecd8563fa31ed34a73bf97367af5b9763a38dede8498b1e533a2944d075` |
| `hq3_revB_HQ4_DB.bin` | 20480 | `b2d7305d1e9ce75c7df85ec7d415a1bdb0ed379f8478345d2bbbf4039b970987` |
| `MGRAS/hq3.u` | 59154 | `5db161029fa339105c446e03c90adea996ea030389287cf7f63f791186f47d7e` |
| `MGRAS/hq3_DB.u` | 59154 | `c1ea0ff2ffe56af7c667edc9023e3222c36a7560596ab4b23d3a81ce27611d33` |
| `MGRAS/hq3_revB.u` | 59154 | `752ecac9e92d690407bb39b3b70d24543a4c565926948bcee9c7e7f21f5f95ef` |
| `MGRAS/hq3_revB_DB.u` | 59154 | `0d55997ec70c4b0c9df00e1c2c3bf93b62905f96843db924c366803d586b0d75` |
| `MGRAS/hq3_revB_HQ4.u` | 59394 | `2d35e2ec932937e3456bfb76da153cd84ed4b3bdddef67580f0b2f5baa95557c` |
| `MGRAS/hq3_revB_HQ4_DB.u` | 59394 | `7ceb50b8891b334ab51de3521d5ac8557faacef9110e3663271659c2328caa26` |

The IRIX 6.5.30 copy of `ge11_revB_HQ4.bin` has the same size (712,704 bytes) but a different hash from the 6.5-base copy above (SHA-256 begins `7040d2b4` and ends `f68cd`; the full digest is not recorded here), so a payload is identified by release, HQ generation, GE stepping, path, size and hash together. A 1996 public IMPACT transcript shows the older HQ3 path loading `ge11_revB.bin` and reporting its byte count; that HQ3/GIO observation does not transfer to the HQ4 path.

### Source-side files (not loaded by the loader; the GE sources are in the `MG/` directory)

| File | Bytes | SHA-256 |
|---|---:|---|
| `MG/mgras_ge.hex` | 1365875 | `d0f2a8c13ae8c67aaadfaef80d3164591ce3320328a69e9fbad166e2145ae8b6` |
| `MG/mgras_ge.u` | 2157802 | `a7782ccf26794c5487fe9790408a9ac53a774138247ae3282b0c762d40fc6c57` |
| `MG/mgras_geif.u` | 2048 | `b7a79c5025a9267c27bca1f30eb0caf8cc9bb6bdd476c0e69ff8ee5be087ab97` |
| `MG/mgras_ge_DB.hex` | 1369750 | `c6ed3e2e500c6c798d6a84f05d1e94350871cb3894c10e0352baa477a662bdfc` |
| `MG/mgras_ge_DB.u` | 2164148 | `0117ecb2315ccdc04031548607b2028d97a0939c0bbb4101491ab793ba04c2b3` |
| `MG/mgras_geif_DB.u` | 2048 | `a30c3624e988f38011a25f7afb02ee78b547cc7a232b69053ee96d938b35335e` |
| `MG/mgras_ge_revB.hex` | 1355150 | `316840694d0197341290be07383be4b474ba7bbc70feaff9efe57c233d3417a8` |
| `MG/mgras_ge_revB.u` | 2143016 | `1db37d13ded6098d79aaf3034ac67c2460befe768af054bcbdb004294c21ac88` |
| `MG/mgras_geif_revB.u` | 2048 | `4b26971c92f411b98a36bdd8629c8ecce9cc3faba2fbf2ed11daee968b45962f` |
| `MG/mgras_ge_revB_DB.hex` | 1359025 | `99685ca16960ff0d1a8e378cd102f8c34e2f3472ce925b267bcc5a869f93e0bf` |
| `MG/mgras_ge_revB_DB.u` | 2149362 | `dd0526556cf942fbb6526de9ff0a30a8aac307411e57f39b951bcc4b9bcd78a3` |
| `MG/mgras_geif_revB_DB.u` | 2048 | `f5e199ebbe9d2e26b47d6233e05bd642bce8323a5f6c97ddc813b9d11991ae87` |
| `MG/mgras_ge_revB_HQ4.hex` | 1358375 | `bf47b0eca54323488ab2c510e573560dad2ec0f156190bf3349428374e3ce5f0` |
| `MG/mgras_ge_revB_HQ4.u` | 2148384 | `83d9bc68c0913463f0d6069c6169eddadebe5a757545450ca60844d8815bdc75` |
| `MG/mgras_geif_revB_HQ4.u` | 2048 | `c63d7616246acef14284d941816e8feb78b8ae1bcdd385adca505bc50c1d0198` |
| `MG/mgras_ge_revB_HQ4_DB.hex` | 1362250 | `8cd0a0be98f08c5889cad29dd1b2ec0beef252d43889982f7323effd34c1f6e5` |
| `MG/mgras_ge_revB_HQ4_DB.u` | 2154730 | `fa379a53c1faf2aacf179169e1ceff57b87798ee6a9fcb18675cc4b33ced89fa` |
| `MG/mgras_geif_revB_HQ4_DB.u` | 2048 | `117aa8a35054a782a1b1554cb22ebbcafe9a82636051d2c3b8c5a74dc084b4eb` |

The diagnostic `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` (54180 bytes, SHA-256 `4cb9468054d05b1f8064dd663f9d0367caca0aa22c3df9822a455246fb202c32`) is run by the loader when `impact_trace` is on; it is not a microcode image.

### Releases

| Release | State | Grade |
|---|---|---|
| 6.5 base (June 1998) | all twelve names, hashes above; HQ listings carry a build banner of 30 April 1998 (`uasm 6.0`) | software expectation |
| 6.5.22 overlay | every name replaced; the two HQ4 host-interface images are byte-identical to the 6.5.30 ones: `hq3_revB_HQ4.bin` `5305381f...3c6d` (full digest in the narrative page), `hq3_revB_HQ4_DB.bin` `94234e97...91b1`. The other ten images and all GE11 images of this release are not held, so not hashed here | software expectation: file names, sizes and checksums are from the 6.5.22 install record (`eoe_6522m`); the two HQ4 host-interface images were unpacked from that set and hashed; the other images were not unpacked ([narrative page](../kernel/microcode-download.md#the-files-held)) |
| 6.5.30 overlay | only the four HQ4 names (`ge11_revB_HQ4`, `ge11_revB_HQ4_DB`, `hq3_revB_HQ4`, `hq3_revB_HQ4_DB`) with their listings and sources are replaced; the GE11 HQ4 images are not held | software expectation: the names are the files listed in the 6.5.30 overlay's `usr/gfx/ucode/`, and the two HQ4 host-interface images in it were hashed; the GE11 HQ4 images are listed but their bytes are not held here ([narrative page](../kernel/microcode-download.md#the-files-held)) |

## File formats

All multi-byte fields in the listings and in the `.bin` files are big-endian. None of the images or listings has a checksum, CRC, length field or version word that a loader checks: the kernel takes the byte length from `fstat` and verifies by reading the board back ([sequence below](#load-sequence)). Software expectation, from the loader and kernel disassembly plus a field-by-field parse of all six images and listings.

### `hq3.bin`, `hq3_DB.bin`, `hq3_revB.bin`, `hq3_revB_DB.bin`, `hq3_revB_HQ4.bin`, `hq3_revB_HQ4_DB.bin`: host-interface images

| Offset | Size | Content |
|---|---|---|
| `0x0000` | 20480 bytes | 5120 words, one 32-bit big-endian word per microcode word, bits 31:24 always zero (24-bit words) |

- No header, magic, segment table or checksum. Word `i` is stored at board offset `RAM + 4 * i` ([sequence](#load-sequence)); the board RAM is 6144 words, so the file covers the first 5120.
- Words `0x000` to `0x1ff` are 256 two-word dispatch slots, slot `t` at word `2t` ([geometry-tokens.md](../../devices/ge11/geometry-tokens.md#how-the-host-interface-program-dispatches-a-token)). Word 0 is `0x838268` in all six images (a jump to `0x268`), word 1 is zero.
- The program ends at word `0x1260` in the HQ4 images; words `0x1261` to `0x13ff` (415 words) are jump-to-self fill, as are the 10 unused dispatch slots (two words each). The fill word is `0x83` in the top byte and the word's own address in the low 13 bits, so an unused address halts.
- The six images differ in code and in the context-area symbols below; the sizes are equal.

### `MGRAS/hq3.u` and its five variants: host-interface listings

The loader opens the listing, reads its first 2092 bytes (`gfxinit` 6.5.30 `0x1000966c`: size 2092, count 1) and takes ten fields from it ([loader record](#the-loader-record-0x6d670009)). The listing is the assembler's container; it is not loaded onto the board. Sizes: 59154 bytes (four HQ3-family files) and 59394 (the two HQ4 files).

| Header word | Content | HQ4 value | Base value |
|---|---|---|---|
| 0 | tag | `0x00030003` | same |
| 1, 2 | offset, length of the build banner | `0x82c`, `0x42` | same |
| 3, 4 | offset, length of the code section | `0x86e`, `0x487c` | `0x86e`, `0x482c` |
| 5, 6 | offset, length of the line table | `0x50ea`, `0x9078` | `0x509a`, `0x8fd8` |
| 7, 8 | offset, length of the table of name offsets | `0xe162`, `0x3a` | `0xe072`, `0x3a` |
| 9, 10 | offset, length of the name strings | `0xe19c`, `0x666` | `0xe0ac`, `0x666` |
| 11 to 522 | 512 32-bit symbol values (loader reads ten of them, below) | | |

Each (offset, length) pair is followed by the next, and the last ends at the file size, in all six files (checked). The earlier note in the disassembler's docstring that header word 4 is an offset is wrong: it is the length of the code section.

The code section is a list of segments, each an 8-byte header (byte address, byte length) and then 4-byte records, one per word, so word address = byte address / 4. A final segment of length 0 marks the end. HQ4 listing:

| Segment | Byte address | Bytes | First word | Words |
|---|---|---|---|---:|
| 1 | `0x000` | `0x2f0` | `0x000` | 188 |
| 2 | `0x2f8` | `0x88` | `0x0be` | 34 |
| 3 | `0x388` | `0x2e8` | `0x0e2` | 186 |
| 4 | `0x690` | `0x80` | `0x1a4` | 32 |
| 5 | `0x718` | `0x90` | `0x1c6` | 36 |
| 6 | `0x7c0` | `0x48` | `0x1f0` | 18 |
| 7 | `0x900` | `0x4084` | `0x240` | 4129 |
| end | `0x4984` | 0 | `0x1261` | |

The gaps between segments are the unused dispatch slots; the end address `0x1261` is where the `.bin` fill starts. The four HQ3-family listings have the same segments except segment 7 (`0x4034` bytes, end `0x4934`). The line table is 8-byte records (instruction address 32 bits, source line 16 bits, index into the name-offset table 16 bits). Jump words in the listing carry symbolic fix-ups; the `.bin` is the authoritative image. The banner reads `uasm 6.0` and a build date, 30 April 1998 04:16:19 to 04:16:48, in all six.

### `ge11.bin`, `ge11_DB.bin`, `ge11_revB.bin`, `ge11_revB_DB.bin`, `ge11_revB_HQ4.bin`, `ge11_revB_HQ4_DB.bin`: geometry-engine images

| Offset | Size | Content |
|---|---|---|
| `0x00000` | `0xAE000` (712704) bytes | 59392 lines (`0xE800`) of 12 bytes: three big-endian 32-bit words, line `n` is program word `n` |

A line holds the 72-bit instruction word `W` as `W[31:0]`, `W[63:32]`, then `W[71:64]` in the low byte of the third word. In every program line the top 24 bits of the third word are zero (checked in all six). Each address the program leaves unused, between its two segments and from its end to `0xE7FF`, is a fill line of three words `0xBAADCAFE`; the engine keeps only the low byte of the third (`W = 0xFEBAADCAFEBAADCAFE`). The loader writes the fill lines like any other. Each `.bin` equals the `.hex` of its program, word for word, over the program lines.

| Image | Segment 1 | Segment 2 | Program end |
|---|---|---|---|
| `ge11.bin` | words 0 to `0x4491` (17554) | `0x4500` to `0xd5d8` (37081) | `0xd5d9` |
| `ge11_DB.bin` | 17581 | 37209 | `0xd659` |
| `ge11_revB.bin` | 17554 | 36652 | `0xd42c` |
| `ge11_revB_DB.bin` | 17581 | 36780 | `0xd4ac` |
| `ge11_revB_HQ4.bin` | 17554 | 36781 | `0xd4ad` |
| `ge11_revB_HQ4_DB.bin` | 17581 | 36909 | `0xd52d` |

The count of fill lines is 59392 minus the two segments (4757 in `ge11.bin`). In all six the first words are two zero words, then `0x77f9c007c88cf80000`, then a transfer to the boot-initialisation module (`0x2702`; `0x271d` in the two `_DB` images); the program starts at word 0.

### `MG/mgras_ge.u`, `mgras_ge_DB.u`, `mgras_ge_revB.u`, `mgras_ge_revB_DB.u`, `mgras_ge_revB_HQ4.u` and `mgras_ge_revB_HQ4_DB.u`: geometry-engine listings

Not loaded. Same container as the host-interface listing with a different magic and 32-byte records.

| Header word | Content | HQ4 value |
|---|---|---|
| 0 | magic | `0x45900003` |
| 1, 2 | banner offset, length | `0x2c`, `0x25` |
| 3, 4 | code section offset, length | `0x51`, `0x1a87f8` |
| 5, 6 | line table offset, length | `0x1a8849`, `0x61680` |
| 7, 8 | name-offset table offset, length | `0x209ec9`, `0x11c` |
| 9, 10 | name strings offset, length | `0x209fe5`, `0x283b` |

The code section is segments of (byte address, byte length, 32-byte records) with word address = byte address / 32, as in the table above; the last segment's address is the program end and its length is 0. The line table is 8-byte records as in the host-interface listing and names 142 source files; module starts in the first-line order give 132 modules. Each 32-byte record is a decoded copy of the 72-bit word at the same address in the `.hex` ([GE11.h](../../devices/ge11/GE11.h)); a driver that loads a `ge11` image never needs it.

### `MG/mgras_ge.hex` and its five variants

Text, one line per program word: four hex digits of address, a space, 18 hex digits of `W`. Lines run over the two segments only (54635 lines for `mgras_ge.hex`).

### `MG/mgras_geif.u` and its five variants

2048 bytes, 512 big-endian 32-bit words. 90 are nonzero, each the address of a GE11 program word below `0xd5d9`. No shipped loader, kernel object or host-interface program reads this file ([geometry-tokens.md](../../devices/ge11/geometry-tokens.md#what-the-geometry-engine-does-with-an-address) says what it is not). Software expectation for the negative: a byte search of every file in this workspace's `root/` for three consecutive entries finds only the six `mgras_geif` files themselves (`mgras_geif.u`, `mgras_geif_DB.u`, `mgras_geif_revB.u`, `mgras_geif_revB_DB.u`, `mgras_geif_revB_HQ4.u`, `mgras_geif_revB_HQ4_DB.u`); their word 0 is zero, unlike the `mgras_ge` listings, whose word 0 is the magic `0x45900003`.

## Load sequence

Offsets are from the board base. HQ3 is the Indigo2 (GIO) group; HQ4 is the Octane and Origin (XIO) group. Addresses are text offsets in `mgras_init.o` of the 6.5.0 Indigo2 archive (IP28) and the 6.5.30 Octane archive (IP30); `MgrasStart` is in `mgras.o` of the same archives. All stores are 32-bit. The "engine ports" are the diagnostic data and address ports: HQ3 `0x050040` and `0x050044` (engine 0), `0x050048` and `0x05004c` (engine 1); HQ4 the same offsets plus `0x8000`. Values written to the address port are engine-internal addresses, not board offsets. Software expectation throughout: the order and the waits are what the code does; what the board does with the writes is the narrative page's unknowns.

| # | Step | HQ3 (Indigo2) | HQ4 (Octane, Origin) | Value | Wait | IP28 text | IP30 text |
|---|---|---|---|---|---|---|---|
| 0 | Board record: engine count (byte `+0x2b`), product (`+0x28`), raster-engine count (`+0x2c`), engine revision (`+0x38`) | | | | | `MgrasGatherInfo 0x8a8` | `MgrasGatherInfo 0xbbc` |
| 1 | Initialise: configuration word with the stall bit (bit 3) set, then the bus word | config `0x050000`, bus `0x050114` | config `0x011000`, bus `0x011008` | config `0x7e8c` (HQ3) or `0x108c` (HQ4) ORed with the argument; bus `0x765b900f` | none | `MgrasInitHQ 0xfac`: stores `0xfc0`, `0xfc8` | `MgrasInitHQ 0x137c`: config built `0x139c`, stored `0x13a0`; bus `0x13ac` |
| 2 | Host-interface image, word `i` of `(length + 3) / 4` | `0x040000 + 4i` | `0x050000 + 4i` | the image word, whole | none between stores | `MgrasDownloadHQ3Ucode 0x432c`: base `lui 4` `0x434c`, stores `0x436c`, `0x4398` | `0x9024`: base `lui 5` `0x9040`, stores `0x9060`, `0x9088` |
| 3 | Read each word back, mask both sides with `0x00ffffff`, count mismatches; the count is the return value | same addresses | same addresses | | none | mask `0x43b4`, `0x43b8`; compare `0x43ec`; count `0x43f8` | mask `0x9090`, `0x9098`; compare `0x90c0`; count `0x90c8` |
| 4 | Geometry-engine routine: save the configuration and bus words | `0x050000`, `0x050114` | `0x011000`, `0x011008` | | | `MgrasDownloadGE11Ucode 0x4404`: loads `0x44b4`, `0x44d4` | `0x90dc`: loads `0x919c`, `0x91b0` |
| 5 | For each engine 0, 1 (up to the count; 5 to 13 repeat per engine): set the stall bit, select the engine in configuration bits 5:4, store, read back to flush | config word | config word | `cfg \| 8`, then `\| 0x20` (engine 0) or `\| 0x30` (engine 1) | none | stall `0x44c4`; select `0x4764` (engine 0) or `0x45d8` (engine 1); store `0x45e8`, read `0x45ec` | stall `0x91f0`; select `0x9828` (engine 0) or `0x9330` (engine 1); store `0x9348`, read `0x9350` |
| 6 | Set bit 6 (`HQBUS_BYPASS`) of the bus word | bus word | bus word | `bus \| 0x40` | 25 microseconds: the store is in the delay slot of the delay call, so it precedes the wait | store `0x45fc`, delay call `0x45f8` | store `0x935c`, delay call `0x9358` |
| 7 | Select the program memory: address port | engine address port | engine address port | `0x00200000` | none | `0x460c` | `0x9360` |
| 8 | Each 12-byte line as three data-port stores, in file order | engine data port | engine data port | `W[31:0]`, `W[63:32]`, third word | sync FIFO empty after every store (step 9) | `0x4640`, `0x466c`, `0x4698` | `0x93d0`, `0x9434`, `0x94a0` |
| 9 | Sync FIFO status, bit 0 must read 0; no iteration limit | `0x070104` | `0x020200` | | spin | `0x4610` and after each store | `0x9364` and after each store |
| 10 | Verify (skipped when the kernel option `mgras_noverify` is set): diagnostic mode, address port then data port | engine ports | engine ports | address `0x40038`, data `0xd1` | sync FIFO empty | `0x4780`, `0x47ac` | `0x9530`, `0x95a8` |
| 11 | Two passes (0 and 1): address port `0x200000 + pass`; address port `0x80000000 \| lines`; set-force-status pulse, then clear pulse; read back three of every six words | pulses at `0x062408`; read port `0x05022c` after a dummy read of `0x050230` | pulses at `0x072408`; read port `0x05822c` after a dummy read of `0x058230` | pulse values `0x62000000` then `0x60000000` (HQ3) or `0xea000000` then `0xe8000000` (HQ4) | 50 ms after each of the count store and the two pulse stores, then 20 microseconds; HQ3 also waits for flag bit `0x40000` at `0x050008` before each read, HQ4 does not | addr `0x481c`, count `0x486c`, pulses `0x4884`, `0x489c`, delay calls `0x4868`, `0x4880`, `0x4898`, `0x48c0`; reads `0x490c` to `0x49d4` | addr `0x961c`, count `0x96a0`, pulses `0x96b4`, `0x96c8`, delay calls `0x969c`, `0x96b0`, `0x96c4`, `0x972c`; reads `0x975c` to `0x97c8` |
| 12 | End diagnostic mode | engine ports | engine ports | address `0x40038`, data `0xd0` | sync FIFO empty | `0x4518`, `0x4544` | `0x9220`, `0x928c` |
| 13 | If the mismatch count is zero, start the engine: address `0x200000` and line 0 again (program counter reset), then address and data pairs `0x40010` / `0x100`, `0x40018` / trim, `0x40000` / `1` | engine ports | engine ports | trim `0x9b61` when the sixth argument is zero, else `0x493`; the caller sets it to `2 < engine revision` in the call's delay slot (IP28 `0x227c`, IP30 `0x1fac`) | sync FIFO empty after each store | address `0x4a38`; line 0 `0x4a68`, `0x4a98`, `0x4ac8`; pairs `0x4b00`/`0x4b28`, `0x4b5c`/`0x4b88`, `0x4bb4`/`0x4bdc` | address `0x9850`; line 0 `0x98bc`, `0x9924`, `0x9994`; pairs `0x99f8`/`0x9a60`, `0x9ac4`/`0x9b28`, `0x9b8c`/`0x9bf0` |
| 14 | Restore the bus word, then the configuration word saved in step 4 | `0x050114`, `0x050000` | `0x011008`, `0x011000` | the saved values | none | `0x4718`, `0x4720` | `0x97e0`, `0x97e4` |
| 15 | `MgrasStart` (the later `GFX_START` request): store the token `0x0000ff04` with the engine count byte as its payload, then `0x00008c04` with the raster-engine count byte shifted right by one, to the command port; then store the configuration word | tokens to `0x070080` (64-bit stores, header in the high word); config `0x050000` | tokens to `0x120400` (64-bit); config `0x011000` | config `((0x7e8c or 0x108c) \| engine count) & ~8`; a kernel option `n` replaces the default with `((n & 0x3f) << 9) \| 0x8c` on IP28 and `((n & 0x1ff) << 9) \| 0x8c` on IP30. The IP30 object also ORs in `0x40000` | none | `MgrasStart 0x22d4`: tokens `0x2344`, `0x2384`; config `0x23d4` | `MgrasStart 0x2058`: tokens `0x214c`, `0x2178`; config `0x21f0` (the `0x40000` is ORed at `0x21e8`) |

- Steps 4 to 14 are one call, `MgrasDownloadGE11Ucode` (IP28 `0x4404`, `0x80c` bytes; IP30 `0x90dc`, `0xb88` bytes). Steps 2 and 3 are `MgrasDownloadHQ3Ucode` (IP28 `0x432c`, IP30 `0x9024`). The kernel skips the engine load when its option `mgras_noge11bin` is set or the engine count is zero. The user-buffer wrapper `MgrasDownload` (IP28 `0x215c`) refuses a length of zero or above `0x100000` bytes, returns 22 for an unknown kind, and returns 5 after a message when either routine reports a mismatch.
- Both objects queue the engine-count token first and the raster-engine token second, both before the stall bit is cleared, so the board's program finds them first. What the host-interface program does with them is in [geometry-tokens.md](../../devices/ge11/geometry-tokens.md#kernel-tokens-and-the-geometry-engine-addresses-they-reach).
- Reset before: `GFX_INITIALIZE` runs the board reset and the configuration default (`MgrasInitialize`, IP28 `mgras.o` `0x1f94`; see the [loader order](../kernel/microcode-download.md#the-loaders-order) and [hq4-host-interface.md](../kernel/hq4-host-interface.md)); the stall bit is set by step 1 and stays set until step 15. Reset after: the host-interface program has no counter-reset write (its start is the stall clear in step 15); the geometry-engine program counter is reset by rewriting line 0 in step 13. No other reset is issued around the loads.
- Verification is the readback of step 3 for the host interface and steps 10 to 12 for the engines, which check all but one word of the file between the two passes; there is no checksum. A nonzero count suppresses step 13 and is counted as an error for that engine.

### Loader record: the file to the kernel

`mgras_init` sends three requests per board on the board's descriptor, in this order. Addresses are `gfxinit` 6.5.30.

| # | Request | Argument record | Address |
|---|---|---|---|
| 1 | `GFX_DOWNLOAD` (`ioctl` 108, `0x6c`) | host-interface image: record `{length, mapped address, kind 3, 0, 0, 0, 0, 0}` | built `0x10009518`, request `0x10009554` |
| 2 | `GFX_DOWNLOAD` | geometry-engine image: same record with kind 11 | built `0x100095f4`, request `0x10009638` |
| 3 | `0x6d670009` (`MGRAS_GE11_CONFIG` in the loader's error text) | twelve words from the host-interface listing | opened and read at `0x10009650` to `0x10009674`; request `0x10009888` |

Each image is opened, `fstat`-ed and mapped read-only and shared (`mmap(0, size, PROT_READ, MAP_SHARED, fd, 0)`), then unmapped after the request. The record is eight 32-bit words in the n32 loader (`sp+1032`: length, `+1036`: address, `+1040`: kind, five zero words); the 64-bit kernel reads it through an ABI translation (`MgrasDownload` takes length at `+0`, a 64-bit user address at `+8`, kind at `+16`).

#### The loader record, `0x6d670009`

Words in the order the loader stores them (`gfxinit` 6.5.30 `0x10009730` to `0x10009888`). Offsets are into the first 2092 bytes of the listing.

| Word | Content | Source | Kernel field (6.5.0 `mgras.o`) |
|---|---|---|---|
| 0 | context count `(0xc000 - base) / size` | computed | board record `+0x660` |
| 1 | context area base | listing `+896` | `+0x664` |
| 2 | context size | listing `+900` | `+0x668` |
| 3 | get-data token | the constant 162 | `+0x66c` |
| 4 | blockxy start | listing `+148` | `+0x670` |
| 5 | blockxy end | listing `+152` | `+0x674` |
| 6 | transfer size | listing `+128` | `+0x678` |
| 7 | raster fill-mode shadow | listing `+384` | `+0x67c` |
| 8 | crambackup | listing `+1072` | `+0x680` |
| 9 | texmode1 | listing `+256` | `+0x684` |
| 10 | emh | listing `+1068` | `+0x688` |
| 11 | screen-resolution word | listing `+1180` | `+0x68c` |

The kernel handler is the `0x6d670009` case of `MgrasPrivate` (6.5.0 `mgras.o`, `0x5a94`): it copies 48 bytes into the board record at `+0x660` and then calls `MgrasGE11EramInit` (`0x62f4`, routine `0x5c8`). The count, base and size are used by `MgrasGlContextInit` (`0xe10`: a bit mask `(1 << count) - 1` at `+0x65c`, a reservation of `base + size * count` words and a table at `+0x690`), `MgrasGlContextAlloc` (`0xeb4`: the first free slot's address is `base + size * slot`) and the eviction routines. So words 0 to 2 are a per-context memory-slot allocator for the geometry engines' external memory. Words 3 to 11 are read by name-less offsets in routines that were not followed; their roles stay as the narrative page records. Software expectation for the field offsets and for the three consumers; the roles of words 3 to 11 are unknown.

#### Table-load destinations

The library copies the listing's 512 symbol values into a global block (offset 44 onward; [gl-commands.md](../opengl/gl-commands.md#batched-register-blocks-and-table-loads)) and takes the destination word of each geometry-engine table load from five of them. Entry `n` is at listing offset `44 + 4n`; values are 32-bit big-endian words read from the six listings under `usr/gfx/ucode/MGRAS/` of the IRIX 6.5.0 set. Established for the offsets and values. The `IP28GR432` library selects only the first four listings; the two HQ4 listings are read by the same rule, but no held library selects them.

| Listing | 128-word table (entry 194, offset 820) | 256-word table (195, 824) | first 156-word block (245, 1024) | second (246, 1028) | third (247, 1032) | context base (213, 896) |
|---|---|---|---|---|---|---|
| `hq3.u`, `hq3_revB.u` | `0x634` | `0x6b4` | `0x8b7` | `0x953` | `0x9ef` | `0xa9b` |
| `hq3_DB.u`, `hq3_revB_DB.u` | `0x634` | `0x6b4` | `0x9c1` | `0xa5d` | `0xaf9` | `0xba5` |
| `hq3_revB_HQ4.u` | `0x6c0` | `0x740` | `0x943` | `0x9df` | `0xa7b` | `0xb27` |
| `hq3_revB_HQ4_DB.u` | `0x6c0` | `0x740` | `0xa4d` | `0xae9` | `0xb85` | `0xc31` |

The values are word addresses in the geometry engines' external memory (inferred, see the destination paragraph of the page above). In every listing the 256-word table starts `0x80` words after the 128-word table, the three blocks are `0x9c` words apart, and the third block ends `0x10` words below the context base. The listing's name strings are source-module names only, so the symbols these entries stand for are unknown.
