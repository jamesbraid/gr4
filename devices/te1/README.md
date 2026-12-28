# te1

Texture Engine 1 (TE1), TETRAM Controller (TR1), and Texture Subsystem for SGI Impact (GR4).

Texture engine and texture RAM registers and loader registers of the Impact graphics subsystem.

Source: driver readings. The IRIX 6.5.30 `IP27GR532` OpenGL client (`libGLcore.so`) and the `mgras.a` kernel members `mgras_tex.o`, `mgras_tex_io.o` and `mgras_texsr.o`, read by disassembly and from command-stream traces; IRIX 6.5.22 client traces; the IRIX 6.5.7 standalone diagnostic (its texture register masks and the TRAM revision test); the OCTANE Technical Report section 4.2. Hashes, routines and offsets are in [the traces page](texture-traces.md). Every register is graded inferred or unknown because a client's writes show what software sends, not what the chip does; promoting one needs a chip description or a board read.

Also searched as: TE1, TR1, TRAM, TRAM1, TETRAM Controller, texture engine, texture RAM, texture subsystem, texture mezzanine, TMEZZ, SI+T, MXI texture option, `mgras_tex.o`, `mgras_tex_io.o`, `mgrTM_*`, `libGLcore`.

[TE1.h](TE1.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [Texture engine: board detection, traced loads and save and restore](texture-traces.md)
- [Pixel texture and volume texture: what the IRIX client sends](pixel-texture-captures.md)
- [MGRAS texture path](texture-path.md)

## Used by

- [MGRAS GL command stream](../../software/opengl/gl-commands.md)
- [MGRAS pixel texture state](../../software/opengl/pixel-texture.md)
- [SGI Impact Graphics (MGRAS / GR4): TRAM Page Desynchronization & Corruption Analysis](../../software/opengl/tram-corruption-analysis.md)

## Behaviour checklist

| Section | Answer |
|---|---|
| register map | [Registers](registers.md#registers) and [where texture state lives](texture-path.md#where-texture-state-lives) |
| reset values | Unknown: what a board reset does to TE1 state, TRAM contents and the texture base (the kernel's texture manager start-up is known, see [reset](texture-traces.md#reset)); would be settled by writing a known texture on a board, resetting it and reading back through the kernel's save path |
| bring-up sequence | [Detecting texture RAM](texture-traces.md#detecting-texture-ram) and [allocation of texture memory](texture-traces.md#allocation-of-texture-memory) |
| interrupts | [Interrupt sources](../../software/kernel/hq4-host-interface.md#interrupt-sources): none of the nine sources names the texture engine or TRAM; texture save and restore waits by polling `0x020200` and HQ flag 16 ([kernel and client save and restore](texture-traces.md#kernel-and-client-save-and-restore)) |
| DMA and descriptor formats | [Kernel and client save and restore](texture-traces.md#kernel-and-client-save-and-restore) and [texture RAM save and restore](texture-path.md#texture-ram-save-and-restore) |
| byte order | [Upload: host texel bytes reach the DMA in R, G, B, A order](texture-traces.md#upload) |
| error behaviour | Unknown: what the board does with a texture register or block number out of range; would be settled by a board test or a published texture engine description ([the TRAM revision register's access path is settled](texture-traces.md#the-tram-revision-register)). Searched the OCTANE Technical Report (section 4.2) and the Octane IDE Reference Guide (chapters 7, 8, appendix A); neither states it. |
| timing and ordering | [Upload, bind and draw as traced](texture-traces.md#upload-bind-and-draw-as-traced) and [the kernel save's waits](texture-traces.md#kernel-and-client-save-and-restore) |
| revision differences | [Texture engine revisions B and D](texture-traces.md#further-readings-from-gr4) and [the texture RAM count by product ID](texture-traces.md#detecting-texture-ram) |
| software expectations | [Texture tokens](texture-path.md#texture-tokens), [what the client sends](pixel-texture-captures.md) and [the X server's use](texture-traces.md#what-the-x-server-does-with-texture-ram) |
| pixel formats and arithmetic | [Texel formats](texture-path.md#texel-formats), [filtering and wrap encodings](texture-path.md#filtering-and-wrap-encodings) and [texture environment](texture-path.md#texture-environment-and-colour) |
| algorithms | [Filtering and wrap encodings](texture-path.md#filtering-and-wrap-encodings), [detail texture](texture-path.md#detail-texture) and [texture coordinates](texture-path.md#texture-coordinates) |
| errata and driver workarounds | [TRAM page desynchronisation and corruption analysis](../../software/opengl/tram-corruption-analysis.md#1-executive-summary--problem-statement) (client bugs, not chip errata) |
| board wiring | [Physical device count per path](texture-traces.md#detecting-texture-ram): four TRAMs per path, one per colour, inferred from the report and the diagnostic |

Checklist: complete

## Cold read

Last read at 025d671c99f8, with this page's changes, on 2026-12-28: 4 gaps fixed, 2 unknown on this checklist, 6 model
approximations listed below. Fixed: the detail texture arithmetic, the colour table's use by texel class, the origin of
a bordered load and when TXLOD bits 15:10 are sent. Partial: not every `perfly`, town-database, volume and pixel texture
trace word could be checked against a raw trace. The held software-send logs cover some `perfly` load words; a new
trace of each scene would settle the rest.

Hardware-only gaps, with the longer list in [the texture path's unknowns](texture-path.md#unknowns):

- Reset state: the model starts TRAM zeroed and the texture base at zero.
- Out-of-range block numbers and table indices wrap in the model (256 pages, 32 entries); the board's behaviour is
  unknown.
- Texel layout inside a TRAM block, the device each TRAM select names and the slice layout of a volume are the engine's
  own.
- Filtering, wrap, level-of-detail and texture-environment arithmetic is the engine's own.
- Detail and colour table arithmetic follow second-hand board readings and are unchecked here.
- The texture base is added to the level tables' block numbers; the hardware's arithmetic is unknown.
