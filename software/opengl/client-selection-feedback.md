# MGRAS client selection and feedback

How the IRIX GL client library runs selection mode on the IMPACT pipe and reads
the hit records back. The command values are in [devices/hq3/registers.toml](../../devices/hq3/registers.toml)
(the `CFIFO_CMD_*` constants); this page carries the rest.

## Sources and grades

Every fact here comes from the stock IRIX 6.5.30 GL client binary, SHA-256
`626d6d94fb5ee207139a1dc234bfc0b94e9c9d0d6d0441b43e4c1c9df2fc9d0d`, read as
machine code. The retained listing has SHA-256
`3e2a7814a17a991d2ef2644e970fe040356faee954d0b0b8f2f99a02512d63c8`. A shipped
binary shows what the software expects the board to accept and return, so every
fact is graded **inferred**. Nothing here is checked against a register manual,
a board capture or a measurement of the hardware. Addresses below are in that
client binary, where the matching ELF resolves the indirect calls.

That `IP27GR532` library is not in this checkout, so its addresses were not
rechecked. The six command forms in the table below were found in the 6.5.0
`IP28GR432` library (the selection module for `0xc400`, `0xc504`, `0xc600`, `0xc704`
and the `0x6100` and `0x6200` brackets, the context module for `0xcb04` and
`0xc900`), which confirms the forms but not the 6.5.30 addresses, the hit record
layout or the zero-result query.

## Mode entry and the command forms

The mode handling starts at `0xd94f130`. The client's API handlers write
these 16-bit command forms to the command FIFO:

| Form | Payload | Role |
|---|---|---|
| `0xcb04` | one word | selection entry; the word comes from the client's per-context state |
| `0xc400` | none | name stack initialised |
| `0xc504` | one name | top name replaced |
| `0xc600` | none | name popped |
| `0xc704` | one name | name pushed |
| `0xc900` | none | leaving selection mode; result handling begins |

**Inferred.** Each form fits the layout of the command-FIFO control word
(`CFIFO_CTL` in `devices/hq3/registers.toml`): the high byte is the command field and the
low byte is the payload size in bytes, so `0xcb04` is command `0xcb` with four
bytes. That is a reading of the bit positions, not a documented opcode table.
The constants are in `devices/hq3/registers.toml`.

## Result fetch

The result fetch at `0xd9ae7d0` is bracketed by standalone forms `0x6100`
(command `0x61`) and `0x6200` (command `0x62`). **Inferred.**

Positive-path reads go through a query wrapper that returns one 32-bit word per
invocation. Query index `0xcec` is read on the zero-result path, where the
client takes an indexed-walk bound and skips the element queries. Reading it
as a bound comes from control flow only, and the device's answer for it is
unknown.

Whether `0x96` and `0x97` (`TOKEN_READBACK_BEGIN` and `TOKEN_READBACK_END` in
`devices/hq3/registers.toml`) are related to the `0x61` and `0x62` brackets is not
established. The encodings differ.

## Hit record layout

The result-writing paths at `0xd9aebe0` and `0xd9aed20` append three kinds of
word per hit: the name count, two depth words, then the names. Each client
record occupies three plus name-count words. **Inferred.** This matches the
record shape in the OpenGL selection description, but the device's own fields
for a positive hit are not established.

In the indexed loop, a cursor `p` starts at zero. The client reads the name
count at `p + 1`, the depth words at `p + 2` and `p + 3`, and the names at
`p + 4` through `p + 3 + name_count`. It then advances `p` by four plus the name
count and compares it with the initial bound. The index `p` itself is skipped
for each record, and its meaning is unknown. The initial bound is not a hit
count and not the client buffer size. **Inferred.**

The third query argument comes from the client's current-context word. Entry to
selection emits `0xcb04` followed by that same word. The positive loop's third
argument is therefore tied to the entry payload by the code, not by a
measurement. **Inferred.**

## Depth words

The two depth words are binary32 values. The client converts each one to
double, multiplies by `4294967295.0`, rounds to binary32, converts back to
double, adds `0.5`, truncates to a signed 64-bit integer and writes the low 32
bits. The scale and addend constants sit at `0x0dad9c58` and `0x0dad96a0`. A
separate merge path takes the lower value as the first field and the higher as
the second before the same conversion. **Inferred.**

This is the client's decoding, not a measured depth precision for the board.

## Feedback mode

The client's feedback path adds no hardware fact here (see the probe result below). Which feedback work the
library does in software, and how feedback interacts with other primitive types,
clipping or overflow, is unknown.

## What a captured run shows

A stock client run on an SI with texture option in an Origin 2000 (a model run; IRIX 6.5.30, renderer string
`IMPACT/1/1/4`, GL `1.1 Irix 6.5`, selected visual RGB12 with X depth 24) rendered two overlapping quads with names 11
and 22 in a 64 by 64 viewport under an orthographic projection over minus one to one. The object depths 0.5 and
minus 0.5 map to window depths 0.25 and 0.75. A selection buffer of 64 words should receive two four-word records.
**Observed** command order in the normalised stream: class-0 operation `0xc5` carries `0x0b` immediately before the
first quad and `0x16` before the second; after the second quad operation `0xc9` precedes the query with index
`0xcec`, answered zero by a model that had no handler for it. With that zero answer the client reported zero hits and
no GL error. The same client in a later run, with the emulator answering the result query, returned two records with
names 11 and 22 and the depth words `0x40000000` and `0xc0000000` in the application's buffer: the window depths
0.25 and 0.75 scaled by `2^32 - 1` (to within the client's single-precision rounding). These are the client's final
words, not the board's fields.

The captured `(0xcec, 1, 1)` zero result matches the result helper's indexed-walk-bound query and cleanup,
bypassing the element queries and `0x6100`; the context byte that selects the path was not logged, so that match is a
control-flow inference. The indirect calls resolve through the client's GOT: with GP `0x0dadd098`, the GOT word at
GP minus `0x7880` points to the query wrapper `0xd990d10` and the word at GP minus `0x7700` to the result helper
`0xd9ae7d0`; the wrapper returns one 32-bit word per invocation. The positive loop's third argument is loaded from
the client's current-context word at `+0x85d0`, which is also what entry to selection (`0xcb04`) sends; the capture
records zero at the entry. The depth conversion constants are the doubles `41efffffffe00000` (4294967295.0, at
`0x0dad9c58`) and `3fe0000000000000` (0.5, at `0x0dad96a0`).

Command-form note: the generic query form `0xa20c` and individual selectors (including `0x32c`) are not sufficient to
identify the selection result; `0xcec` and its indexed walk only mean selection inside the `0x6100` / `0x6200` result
framing.

The public OpenGL 1.2.1 selection array, for comparison, stores `[name_count, min_depth, max_depth, names...]` with
the depths as unsigned integers formed by scaling window-space z in [0, 1] by `2^32 - 1` and rounding to nearest.
The private query path above uses a different representation (binary32 words converted by the client). The result
walk indexes its backing words with a stride of `4 + name_count` while each emitted record holds `3 + name_count`
words; keep the two layouts distinct.

## Public selection behaviour the client follows

The public OpenGL 1.2.1 specification (14 October 1998, printed pages 170 to 171) defines selection mode and hit
records: the name stack, one record per hit batch, and the minimum and maximum window-space z of the post-clip
vertices since the previous record, with names listed bottom to top. Primitives hit between two name-stack or
render-mode commands share one record and widen its depth range; a name-stack command or a render-mode call flushes
the pending hit, and leaving selection flushes the last one. Selection writes no colour, depth or stencil fragments,
and a hit does not depend on framebuffer visibility. A culled polygon does not hit, and `PolygonMode` does not change
which polygons select. A wholly clipped primitive records no hit. This is the public software contract the client
library follows; the arithmetic the board's geometry engine uses for these bounds is **unknown**, settled by a
captured positive-hit query answer from a board or a decoded GE program.

## Feedback

A feedback probe (pass-through marker 17.25, a red point, a green line and a blue triangle through `GL_POLYGON`,
`GL_3D_COLOR`, 48 returned values: marker, token kinds, vertex counts, window coordinates, depth and RGBA colour)
returned all 48 expected values in the same stock client, including a line-reset token, with floating-point tolerance
0.001. It shows the library performs feedback without a board result for these primitives; it does not show which work
the library does in software, other primitive types, clipping or overflow behaviour.

## Unresolved

- What query index `0xcec` returns and what the skipped index `p` means.
- Whether the name count, the two depth words and the names are the complete
  hit contract for the device.
- Whether the selection-entry payload is the same word on every path.
- Selection behaviour for primitive types other than filled quads, and for
  clipped or overflowing hits.
- Any register-level behaviour of the pipe on selection. Only the client side
  has been read.
