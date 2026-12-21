# GE11 external memory, context slots and two-engine transfers

Also searched as: ERAM, `MgrasEramRead`, `MgrasEramWrite`, external RAM, geometry engine context save, context
switch transfer, second geometry engine, per-engine transfer, "late word".

How the kernel saves and restores a context through each geometry engine's external memory, and what that shows
about reaching the second engine. The register and control-block definitions are in [GE11.h](GE11.h); the
program image is in [image-container.md](image-container.md).

## Sources and grades

Kernel graphics objects of IRIX 6.5.22 and 6.5.30, read by disassembly, and the gr4 traces of 6.5.22 on an
Indigo2 emulator (each engine pair behaves as the kernel code does; they are not board observations). **Software expectation**
means the kernel code does it; **inferred** means the traces fit and another reading survives.

## Context slots in ERAM

**Inferred.** Each engine has its own external memory of 64K words. Fixed-size context slots fill its low part. On
6.5.22 they are `0x17c7` words apart, starting at `0xa9b` (the kernel's), then `0x2262` (the X server's), `0x3a29`,
`0x51f0` and so on, about ten resident at once. One 6.5.30 eviction trace moved `0x1854` words per context, so the
slot size depends on the release. Client tables too big for a slot, such as a 4096-entry pixel map, live in board
memory outside the slots and are re-sent before each use.

## The kernel repeats each transfer once per engine

**Software expectation.** `MgrasEramRead` (text offset 0x1058) loops once per engine, taking the count from the board record's
engine byte, and advances the host buffer by the word count times four each pass. `MgrasEramWrite` loops the same
way. No word it writes names the engine: the command words of the two passes are identical, so order alone selects
the engine, and which engine answers which pass is the host-interface program's choice (not derived).

**Inferred.** On a 6.5.22 two-engine board the save reads `0x17c8` words from slot S for engine 0 and `0x17c8` words
from S minus one for engine 1, each into its own `0x17c7`-word half of one host buffer. The restore writes each half
back to S in 900-word chunks, ending each engine's set with the end-of-set token. Both engines receive every state
command, so their saved GL state should match.

### Why the second read starts one word low

**Software expectation** (kernel code). The read tests bit 2 of the host buffer address (text offset 0x11ec). When it is set the pass reads
one word lower and one word more. The second pass starts at an odd word only because a slot is an odd number of words,
so the shift reads as a host-buffer alignment rule and not an engine behaviour (the board's side is not shown). This replaces an inference in GE11.h that
read the extra word as engine 1's output arriving one word late.

**Unknown.** What makes the second pass reach the second engine. A test: give each engine a different word at one
ERAM address, issue two identical pass-through reads, and see which engine answers each; or read the pass-through
handlers in the host-interface program (its instruction format is not decoded here).
