# Readings: GE11-facing routines of the IP28 `libGLcore.so`

IRIX 6.5.0 build. The command port is at `0x074080` in the client's address space and every store there is one
32-bit word. Token numbers are in [geometry-tokens.md](../geometry-tokens.md).

- `InitTables` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda6e488
  **Established.** Loads five tables into engine external memory with token `0x82` (header `0x00008204`): 128 and 256 floats computed by a math call on a negated index times a constant, then three 156-word tables copied from static data, 624 bytes apart, each block led by five descriptor words and followed by a zero word.

- `__glMgr_InterpretDL` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda7949c
  **Established.** Walks a compiled display-list block whose first word is the word count. It steps over inline blocks (bit 31 set) by their byte count and, for each command header, branches on the opcode in bits 20:8 (values 0, 2, 7, 8 and `0x38` have their own handlers, and 2 has two, chosen by a context byte); it returns the address past the block. This is the software replay path, not the board's.

- `__glMgrim_Enable` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda9b88c
  **Established.** Hardware side of `glEnable`: a tree of comparisons on the capability, each branch setting context flag bits and writing that capability's state tokens to the port, among them `0x00007504` with the enumerant (0xda9b9e0), `0x00006604` (0xda9bc48) and, for `0x2a01`, `0x0000e804` (0xda9bdd4). An unknown capability raises error `0x500` (0xda9ba9c).

- `__glMgrim_Disable` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xda9d65c
  **Established.** Mirror of the enable routine for `glDisable`: it clears the same context bits and, where `glEnable` sends the enumerant, sends header `0x00007604` (0xda9d7bc) or a zero payload, such as `0x00006604` with 0 (0xda9d9a4); `0x00006d04` with 0 is sent at 0xda9dbdc.

- `__Mgr_ReturnMode` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdaae884
  **Established.** The client's query: it stores `0x20000` to board offset `0x07000c`, sends `0x0000a20c` and its three arguments to the port (0xdaae8d4 to 0xdaae8ec), then branches into the shared poll that waits for the answer word. The engine address to query is the first argument.

- `__glMgrim_GetMinmaxEXT` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdacd218
  **Established.** Answers `glGetMinmaxEXT` for target `0x802e` (error `0x500` otherwise, `0x502` inside begin and end). It reads eight words per geometry engine from engine memory, through a DMA helper when that is usable or word by word through the query call, takes the component-wise minimum and maximum across engines (records 32 bytes apart, missing components from a constant), packs the result in the requested format and type, and clears the store when the reset argument is 1 (0xdacd850).

- `__glMgrGetSelectData` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdacdb70
  **Established.** Drains selection hit records from the engines. It queries a count, then that many words. When the context byte at `+0x9ca3` is not 1 it repeats this after sending token `0x61` (0xdacdc2c) and merges the two streams in order of their sequence words, counting hits at context offset 4616. Both paths end with token `0x62` (0xdacdda0). Inferred that the byte is the engine count.

- `__glMgrGetFeedbackData` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdace740
  **Established.** Drains the feedback record words by the same query calls. With the byte at `+0x9ca3` equal to 1 it writes each word to the application's buffer; otherwise it collects one list, sends token `0x61` (0xdace7f8), collects a second and interleaves them at marker words equal to a float constant, returning the number of words written.

- `__glMgrInitPixelPipe` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdaf02a4
  **Established.** Prepares the client's pixel-transfer state before an image operation: it computes the unpack stride and skip bytes with a helper call (0xdaf02d0), copies the unpack parameters into the structure at context `+1432`, and runs the list of span-modifier callbacks at context `+32108` and `+32132` over a four-float vector. It stores nothing to the command port.

- `feedback` in `usr/gfx/arch/IP28GR432/libGLcore.so` at 0xdb41c54
  **Established.** Writes one vertex into the feedback buffer on the software path, according to the feedback type at context `+4584` (`0x600` to `0x604`): window x, y (flipped by a context flag), then z, w, colour and four texture words from the vertex record at offsets 128 to 136, 4 and 48 to 60, each through the one-word buffer writer it calls (0xdb41cf0). It does not use the engine.

## Public entry stubs

```family
binaries: usr/gfx/arch/IP28GR432/libGLcore.so
members: glColor4f, glVertex2s, glVertex2sv, glVertex3f, glPushAttrib, glGetBooleanv, glGetFloatv, glIsEnabled, glViewport
match: 8c 19 .. ..  03 20 00 08  00 00 00 00
field: slot = u16be@2
shape: Three words: load t9 from a low absolute address, jump through t9, empty delay slot.
varies: The slot, the 16-bit address the first word loads from.
role: Established. Each exported GL call is a jump through its own word of the process's dispatch table, at the address the first instruction holds (`glColor4f` 0x16c4 at 0xdbd89ac, `glViewport` 0x12e4 at 0xdbd969c), so the routine that sends tokens is whichever one that word points to at the time.
```
