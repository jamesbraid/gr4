# Pixel texture and volume texture: what the IRIX client sends

Also searched as: pixel texture, `SGIX_pixel_texture`, `SGIX_impact_pixel_texture`, `GL_PIXEL_TEX_GEN_MODE_SGIX`,
`0x832b`, volume texture, `glTexImage3DEXT`, `TexImage4DSGIS`, 4D texture, texture colour table,
`GL_TEXTURE_COLOR_TABLE_SGI`, register `0x18a`, `MDDMA_CNTRL`, Q filter, alpha shift.

The register values and packets the stock IRIX 6.5.30 OpenGL client sent for 3D and pixel textures on an SI board
with texture, as traced in an emulator. They are client observations: **established** as what was sent and **not**
decoded register fields or evidence of what a board does. The client's control word is also described on [MGRAS pixel
texture state](../../software/opengl/pixel-texture.md); the texture registers are on [texture-path.md](texture-path.md)
and the load words on [texture-traces.md](texture-traces.md). No physical board was tested.

## The sampler state per volume depth

Every case sends `0x111` (TEXMODE1) = `0x40859` and TXLOD `0x183` = 1.

| Volume depth | `0x180` TEXMODE2 | `0x181` TXSIZE | `0x18c` TXCLAMPSIZE | `0x18a` enabled | `0x18a` after the draw | Texture upload header (`0x8d20` words) |
|---|---|---|---|---|---|---|
| one slice | `0x815804` (one capture: `0x810004` in a synthetic fixture) | `0x1112` | `0x4002` | `0x3c040045` | `0x3c040044` | `4, 0, 0, 1, 0, 1, 0x511a, 0x98` |
| two slices | `0x815804` | `0x81112` | `0x4002` | `0x40445` | `0x40444` | `4, 0, 0, 1, 0, 2, 0x511a, 0x198` |
| four slices | `0x815804` | `0x101112` | `0x4002` | `0x4040845` | `0x4040844` | `4, 0, 0, 1, 0, 4, 0x511a, 0x198` |

The words `2, 0, 0, 2, 0, 1, 0x4fc5, 0x98` under header `0x8d20` are the enabled pixel draw's own transfer (the pixel sender), not the texture
upload. The upload's source in the one-slice case was 16 bytes, `ff0000ff 00ff00ff 0000ffff ffff00ff`, the probe's four RGBA texels in API row order,
and the two-slice upload's descriptor length doubled to 32 bytes; both register words `0x1a1` = `0x34026` and `0x1a2` = `0x120` were sent for the
one-slice case and the two-slice call kept both. The model-side reading of the one-slice image as 4 by 2 is an interpretation, not the API
dimensions. For the ordinary (non-pixel) depth-two textured point the client's upload geometry is (0,0) to (2,2) with size `0x20002`, routine `0x511a`
and flags `0x198`. Software expectation: what the client sent.

The program-data packet of the enabled 2 by 2 pixel draw loads nine words at `0xe34`: `0, 0, 1, 2, 0x00020002, 1, 1, 1, 0`. A synthetic
fixture used `0, 0, 1, 1, 0x00020002, 1` for the first six. Read as inclusive endpoints the captured Y extent is three rows, which disagrees with
the packed 2 by 2 size; which of the two the hardware uses is **unknown** and would be settled by a native 2 by 2 volume draw.

`0x18a` carries four words in its record: the register, the value, `0x300` and `0x183`. Enabled and cleared values
differ by bit 0. The ordinary (non-pixel) textured point uses the same upload header and payload sizes, with draw
controls TXSIZE `0x81112` and MDDMA `0x444` at depth two and TXSIZE `0x101112` and MDDMA `0x4000844` at depth four.
The four-slice upload's first transfer was a 64-byte pitch and one 64-byte row; the pixel input was 16 bytes.

Rectangular RGBA8 volumes (enabled and cleared `0x18a`; each pair differs by bit 0): 4 by 2 by 2 `0x40449`, `0x40448`;
2 by 8 by 2 `0x404c5`, `0x404c4`; 8 by 2 by 2 `0x4044d`, `0x4044c`; 8 by 2 by 4 `0x404084d`, `0x404084c`. These support
width and height deltas for the listed shapes only. At 64 texels wide the ordinary MDDMA words were `0x08800918` and
`0x08800998` and the enabled pixel words `0x08840919` and `0x08840999` (depth four).

The `0x18a` values are client words; [their decode](#what-the-0x18a-words-encode) is inferred. Where
volume sampling was exercised in an emulator the client's output matched at the sizes tested (up to 64 by 64 by 4
and 32 by 32 by 16 and 16 by 16 by 64, each 65,536 source bytes); that bound is a limit of the emulator's storage,
not a texture-RAM capacity.

## What the `0x18a` words encode

**Inferred** from the words above and the 128 by 128 by 64 load on [the traces page](texture-traces.md#volume-loads).
Bits 5:2, 9:6 and 13:10 are log2 of the volume's width, height and depth for every listed shape (2 by 8 by 2 gives 1, 3,
1; 8 by 2 by 4 gives 3, 1, 2). Bits 25:23 are 0 for the small volumes, 1 for the 64-wide ones and 3 for 128 by 128.
Bits 29:26 equal bits 25:23 plus log2 depth, less one, in every word (15 for one slice, `0x3c040045`, whose bit 29 falls outside the diagnostic's 29-bit mask). By the same
decode the two 64-wide shapes are 64 by 16 by 4 and 64 by 64 by 4. Bit 0 is set for the pixel texture draw and cleared
after it. Bit 18 is set in every pixel texture word and clear in every ordinary draw word.

## Texture colour table

**Established** as the words the client sends. The table upload writes `0x15c` = `0x90000000`, then exactly 768 writes
to `0x15d`: red, green and blue, 256 bytes each (an entry of width `w` expands into `floor(256 / w)` repeated byte
writes). No fourth channel is sent. With the table enabled TEXMODE1 changes from `0x40859` to `0x4e859` (bits 15:12 set
to `0xe`); the client's state sender clears bits 12 to 15 and sets `0xe000` on its RGB-compatible path. The table is
applied after filtering and before the texture environment (the public specification). Alpha lookup is **unknown**:
with a visual reporting eight alpha bits the enabled draw kept alpha 255 where the table expected 0, and
`glGetColorTableSGI` returned `GL_INVALID_ENUM` on IRIX while the format and width queries returned RGBA and 256 and
every channel size query returned zero, so whether alpha is stored is not shown. A capture of an RGBA table's upload
with distinct alpha values would settle it.

## Alpha shift and Q filter

**Established** from the client's code and the public enum registry.

- `GL_PIXEL_TEX_GEN_ALPHA_LS_SGIX` (`0x8189`) and `GL_PIXEL_TEX_GEN_ALPHA_MS_SGIX` (`0x818a`) store one or zero at context
  offset `0x9250`; a nonzero state makes DrawPixels set bit 22 of the emitted object word. The zero branch leaves the
  word unchanged, so the clearing transition is not shown.
- `GL_PIXEL_TEX_GEN_Q_CEILING_SGIX` (`0x8184`), `ROUND` (`0x8185`) and `FLOOR` (`0x8186`) are accepted for texture
  parameter `0x2801` and stored at `+0x7c` of the texture object. Round and floor take separate branches that make the
  same update (clear bits 18 and 19, set bit 18 of the word at `+0x58`); ceiling skips it. Why round and floor give
  identical bits is **unknown**: the client's code shows the branches, not the intent, and a draw on a board with a fractional Q coordinate under each mode would show whether the hardware tells them apart.
- `GL_PIXEL_TEX_GEN_MODE_SGIX` (`0x832b`) returned `GL_INVALID_ENUM` from a get on IRIX 6.5.30, and no enable selector
  was found for the client.
- `TexImage4DSGIS` accepts targets `0x8134` and `0x8135` and keeps depth and extent in separate image-description state,
  but the extension was not advertised in the client's extension list and no distinct upload field for extent was found.
  Q division, fourth-dimension interpolation and physical storage are **unknown**; the public specifications are
  incomplete on rasterisation. A capture of two otherwise identical 4D images differing only in extent would settle the
  upload field.

## What is not shown

Texture storage layout inside a volume, the physical capacity of texture RAM for volumes, the board's sampling
arithmetic and what the board does with `0x18a` stay **unknown**. A capture on a board, or the diagnostic's volume tests
decoded, would settle them. Float readback of rows of 48 or more RGBA floats failed in the emulator and is not a board
statement.
