# MGRAS client float pixel input

What the stock IRIX 6.5.30 OpenGL client (`IP27GR532` `libGLcore.so`, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`) sends for `glDrawPixels` with `GL_FLOAT`
RGB or RGBA input, as decoded from model runs on an SI with texture option in an Origin 2000, plus the same
requests on an Octane SI. The pixel program, parameter-load and `0x8d20` draw framing are in
[per-call details](gl-command-details.md#pixel-transfer-programs-and-zoom) and [the GL command stream](gl-commands.md#pixel-images);
reads are in [client pixel read](client-pixel-read.md).

Also searched as: float `glDrawPixels` on IMPACT, `GL_FLOAT` pixel upload, `0x1b4` unpack block, `0x1d6` unpack
block, transfer record `0x159` `0xc00083`, inline float rows, 47-pixel chunk, `0x800002f0`.

## Grades

What is written here is what the client sent, not what the board converts: a model run shows the client's words,
never the board's arithmetic. The conversion the board applies to float components is unknown (the pixel program
routines are in the GE program, which is not executed here). Observed words are labelled **observed**; readings
another reading survives are **inferred**.

## Float RGB (observed)

- The client selects program entries `0x1655` and `0x3e65`. Its unpack block `0x1d6` holds
  `0x1c, 0x40f2, 0x464, 0, 2, 6, 0xfffffee4, 0x3f800000`, and the later block `0xe43` ends `4, 0, 0`. The transfer
  record `0x159` is `0xc00083`. The draw header `0x8d20` carries `6, 0, 0, 2, 0, 1, 0x49d0, 0x18`.
- Two inline data blocks of six 32-bit words each, one row of two pixels per block. Big-endian 64-bit port writes
  carry two consecutive words, high word first. The words are the binary32 values of the normalised RGB
  components: row one `0x3e808081, 0x3e808081, 0, 0x3f3fbfc0, 0x3e808081, 0`, row two `0x3e808081, 0x3f3fbfc0, 0,
  0x3f3fbfc0, 0x3f3fbfc0, 0`. There is no packed-byte conversion in these blocks. A program header seen for the
  complete RGB path holds, twice, `8, 0x1655, 0, 0x3e65, 0x1d6, 0x156a, 0x1b4, 0x352d, 0xdf3`.

## Float RGBA (observed)

- The client selects entry `0x3e65` without the RGB unpack entry. Its `0x1b4` block holds `2, 0, 0x4064, 0x464,
  0x44`, `0xe43` again ends `4, 0, 0` and `0x159` stays `0xc00083`. `0x8d20` carries `16, 0, 0, 1, 0, 1, 0x49d0,
  0x18`. The program record holds, twice, `6, 0x3e65, 0, 0x156a, 0x1b4, 0x352d, 0xdf3`.
- Two inline blocks of eight words, R, G, B and A binary32 components of two pixels: row one `0x3e808081,
  0x3e808081, 0, 0x3f800000, 0x3f3fbfc0, 0x3e808081, 0, 0x3f800000`, row two `0x3e808081, 0x3f3fbfc0, 0,
  0x3f800000, 0x3f3fbfc0, 0x3f3fbfc0, 0, 0x3f800000`. The probe's byte control is the same four colours with each
  byte divided by 255.0, so `0x3e808081` is 64/255 and `0x3f3fbfc0` is 191/255 as binary32.
- RGB input supplies alpha 1.0 (the public GL rule; the client's RGB program carries the fill value `0x3f800000`
  in its unpack block).

## The size word of the `0x1b4` block

The final word of the `0x1b4` unpack load varies with the image area (observed for RGBA float):

| Request | Final `0x1b4` word | Complete tuple after the count word 5 |
| --- | --- | --- |
| 2 x 1, 1 x 2 | `0x24` | `[1, 0, 0x4064, 0x464, 0x24]` (2 x 1) |
| 2 x 2 | `0x44` | `[2, 0, 0x4064, 0x464, 0x44]` |
| 2 x 3, 3 x 2 | `0x64` | |
| 2 x 4, 4 x 2 | `0x84` | |
| 32 x 1 | `0x204` (first value `0x10`) | |
| 2 x 32 | `0x204` | `[0x10, 0, 0x4064, 0x464, 0x204]` |

Through eight pixels the word equals `16 x pixel_count + 4`, and 32 x 1 fits it too (`0x204`); 2 x 32 (64 pixels)
sends `0x204`, not the `0x404` the formula would give, so the word is not a plain area formula (**inferred** client
signature). The first value in the tuple also varies with the shape (1 for 2 x 1, 2 for 2 x 2, `0x10` for 2 x 32 and
32 x 1). These are signatures of the client's loads, not definitions of the register fields.

## Wide rows

- A 48-pixel float row is sent as a first 47-pixel block `0x800002f0` (752 bytes, byte-offset field 2 in bits 23:22)
  followed by a remainder block with offset zero (one pixel, or the 17-pixel remainder case); the captured payload
  begins with the first RGBA component. The offset field is therefore not always zero for float RGBA input. Its
  meaning beyond the byte offset of the first payload byte is unknown.
- 64-pixel float rows (64 x 1, 64 x 2) use a DMA-marked packet ending `0x2f0` and an unpack tail `0x2f4`; their
  descriptor and channel payload were not decoded. A 64 x 2 capture supplied only 1,024 bytes for a 2,048-byte
  rectangle (**observed**; why is unknown). Do not read them as ordinary inline float data merely because the
  API type is `GL_FLOAT`.
- Float output on read is covered in [client pixel read](client-pixel-read.md#float-output).

## Octane SI

On an Octane SI (widget 11, R10000, 128 MiB, stock IRIX 6.5.30) the ordinary 2 x 2 RGBA byte, RGBA float, RGB byte
and RGB float draws, and a 2 x 2 RGBA byte corner-position control, each read back `404000ffbf4000ff40bf00ffbfbf00ff`
and matched the X image. One-row byte and float controls at the corner and non-corner positions failed in a model
run: X images black, GL readback `0011000000110000`. The failure is therefore not specific to float conversion.

## Unknown

| Unknown | Settled by |
| --- | --- |
| Float-to-component conversion arithmetic and rounding in the GE program; handling of non-finite input; transfer scale, bias and maps with float input | executing the GE program on traced words, or a board capture |
| The meaning of the first value and the final word of the `0x1b4` block and of the inline block offset field | a probe varying one dimension at a time, with the loads traced |
| The descriptor and channel payload of 64-pixel float rows and the missing half of the 64 x 2 capture | a fresh trace of the wide rows with the DMA setup |
