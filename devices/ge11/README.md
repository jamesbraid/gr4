# ge11

Geometry Engine 11 (GE11) Vector Floating-Point Processor for SGI Impact (GR4).

Geometry engine control registers of the Impact graphics subsystem.

Source: driver and diagnostic readings.

[GE11.h](GE11.h) is the commented C description of the chip; the values are in [registers.toml](registers.toml), each graded and sourced, and the generated reference page is [registers.md](registers.md).

## More in this directory

- [GE11 geometry tokens: the path from the host to the geometry engine](geometry-tokens.md)
- [IMPACT microcode files: names, hashes, formats and the load sequence](../../software/ucode/microcode-files.md)
- [GE11 microcode word: what the shipped images show](program-format.md)
- [GE11 vertex, colour, normal and texture-coordinate tokens](vertex-token-path.md) (how tokens 0x00 to 0x08 reach the engine)
- [GE11 output window and the raster register stream](ge-to-re-stream.md) (which window addresses name which raster register)

## Used by

- [gr4 ioctl request statements](../../software/kernel/ioctl-requests.md)
- [MGRAS GL command stream](../../software/opengl/gl-commands.md)
