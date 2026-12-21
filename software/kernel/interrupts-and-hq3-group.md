# MGRAS interrupts on an Origin host, status bits, and the Indigo2 register group

Three leftovers of the host-interface interrupt block: what the IRIX kernel puts in the interrupt-destination words when the host is an Origin or Onyx2 (IP27) instead of an Octane (IP30), whether the status bits the context switch and the buffer swap use can be read without being enabled, and where each host-interface register sits on an Indigo2 (HQ3 on a GIO64 slot) next to its Octane (HQ4 on an XIO widget) counterpart. The interrupt block, its sources and the Octane destination words are in [hq4-host-interface.md](hq4-host-interface.md); this page extends it. Earlier settled facts are cited by gr4 commit: `45d27ad` and `ecd1edf` for the program start and the control commands, `a33c43a` for the boot calls.

## Sources and grades

- `mgras_init.o` and `mgras.o` from the IRIX 6.5.30 IP27 `mgras.a` (SHA-256 `c3b1faac9a98280b117cd9f054c4c737d1f9844d697b8ed17bfd7e70b8e7134f`) and IP30 `mgras.a` (`32a535dc595727594b6ddf50897d87fced83202f5f78d271d22d97ab330f4614`), and from the IRIX 6.5.22 IP28 (Indigo2 R10000, GIO64) `mgras.a` (SHA-256 prefix `ce4cd9a23f54`), read as disassembly. Offsets below are text offsets inside the member named.
- IRIX 6.5.7 source, the standalone graphics diagnostic's hardware constants and its host-interface register tests (read in our own words, no file names), for names and widths.

Grades: **software expectation** is a store, load or constant read in an object or source, and what a writer therefore assumes of the board; **inferred** and **unknown** as in [AGENTS.md](../../AGENTS.md#7-published-documents). **Established** and **observed** are as in [AGENTS.md](../../AGENTS.md), and so is **approximation**. Nothing here is from a board.

## Interrupt-destination words on an Origin or Onyx2 host

The IP27 `MgrasSetHQ4IntrVectors` (`mgras_init.o` 0x8d8) matches the IP30 routine at 0x7a8: both are 95 instructions with the same mnemonics, upper halfwords and relocation targets, and 12 instructions differ only in their 16-bit displacement, which is the per-board record layout (for example `ld a0,2016(s1)` against `ld a0,1976(s1)`) (the four handler vectors are the halfwords at +2048, +2050, +2052 and +2054 of the IP27 record, +2008 to +2014 in the IP30 one). **Software expectation**, by diffing the two listings. So the page's earlier statement that they match is now read, not assumed.

The routine is called once per board. It keeps the five words in a per-board table (a "built" flag, 4 bytes per board index, at +640 of a global table; the words at +656 with a stride of 28 bytes per board), builds them on the first call and on later calls stores the saved words again. It builds them from three inputs: the vectors of the four interrupt handles, the target widget number (`xtalk_intr_target_get`, low 8 bits, used as 4 bits) and the 64-bit address (`xtalk_intr_addr_get`) of the first handle. Software expectation formulas:

| Word | Stored at | Value | Grade |
|---|---|---|---|
| vector word | board `0x011070` | `(retrace vector << 16) \| (general vector << 8) \| low-water vector`; bits 31:24 are zero (the fourth halfword is cleared) | software expectation |
| destination upper | board `0x011060` | `0x20000000 \| ((target & 0xf) << 24) \| ((address >> 32) & 0xffff)` | software expectation |
| destination lower | board `0x011068` | `address & 0xffffffff` | software expectation |
| widget copy, upper | window offset `0x30` (32-bit store) | `((error vector) << 24) \| ((target & 0xf) << 16) \| 0x00100000 \| ((address >> 32) & 0xffff)` | software expectation |
| widget copy, lower | window offset `0x38` | `address & 0xffffffff` | software expectation |

These are the words the Octane routine writes ([hq4-host-interface.md](hq4-host-interface.md#where-the-boards-interrupt-packets-go)). What differs on IP27 is only the inputs.

**Inputs on an Origin or Onyx2 (inferred).** The target is the widget number of the node's Hub as seen from the board, and the address is the Hub's pending-interrupt write register in crosstalk form, `0x8000_0180_0090 + (nasid << 38)` for the node of the CPU chosen for the handle ([hq4-host-interface.md](hq4-host-interface.md) derives it from the kernel's Hub interrupt allocator, which is in the kernel image and not in the `mgras.a` objects). With that address the words are:

| Word | For nasid n |
|---|---|
| `0x011068` | `0x01800090` |
| `0x011060` | `0x20008000 \| ((target & 0xf) << 24) \| (n << 6)` |

The vectors are the Hub's interrupt bit numbers handed out per handler and differ per boot (**inferred**). The formulas are software expectation; that the Hub address is `PI_INT_PEND_MOD` and that the Hub reads the write's data as "set pending bit" is the generic widget behaviour and not read from the board.

**IP27 attach also does Hub work that the IP30 attach does not (software expectation as calls, not decoded as values).** `mgras_attach` (0x4c0): it reads a per-node Hub register at a base from the object's literal pool and, when its nibble `(value >> 4) & 0xf` is below 4, goes to an error path with two `cmn_err` messages (a Hub revision or presence check; the register and the failure text were not resolved). It calls the local `hub_set_fire_n_forget(nasid, widget)` (0x12e0) both here (0x628) and in `MgrasFindBoardAddr` (0x2d8): that routine ORs bit 42 into the 64-bit Hub register at offset 0x198 plus 8 times the widget index from a Hub-space constant of the literal pool (the widget index is the widget number for 0 to 7 and the widget number minus 7 above). From its name the bit lets writes to that widget post without waiting for a response; the register is **unknown** (it was not matched to a Hub register definition). A HAL for an Origin host needs the same Hub setting before the board's DMA and interrupt writes behave as under IRIX (**inferred**).

**The Hub revision check, and the text it prints.** The 6.5.30 and 6.5.22 IP27 `mgras.a` carry this message,
two lines under the title `INCOMPATIBLE HARDWARE`: the installed graphics hardware requires its master node to have a hub
chip of version 2.3 or better (read from the archive's strings; **software expectation** that the text is shipped).
That it is what `mgras_attach` prints when the nibble `(value >> 4) & 0xf` above is below 4 is **inferred**: the
two `cmn_err` calls sit on that branch and no other message in the archive mentions a hub. Which Hub register
the value comes from is still **unknown**; "revision code 4 or higher" is the code's threshold and "version 2.3" the
message's wording, so code 4 reads as 2.3 and the table that maps codes to versions is not in this archive.
In guest runs on the project's emulator (model behaviour, not hardware), an Origin 200 or 2000 whose Hubs reported code 3
(2.1) printed the banner and IRIX refused to attach the Solid Impact board, so no window system started, and code 5
attached it; code 4 was not tried. Published `hinv` listings of IP27 machines with graphics show `HUB ... Revision 5`, which
is community evidence, not a manual. So an Origin host model that fits a board needs a master-node Hub that reports at least
code 4, and 5 is the value seen on real machines.

## Reading status bits without their enables

The general handler of every build reads the status word and the enable word separately and ANDs them in software (HQ4: reads of `0x011020` then `0x011040`; HQ3: `0x050008` then `0x050018`, then a mask of `0x7fffff`). So the status word is not pre-masked by the enable in what the code expects; that the hardware latches a source whether or not it is enabled is **inferred** from the software mask.

| Bit | What the software shows | Rating |
|---|---|---|
| 10 (swap finish) | The swap scheduler tests `0x020010 & 0x401` before it sets the bit 10 enable (`0x400` to `0x011040`). So bit 10 reads in the user flag word with its interrupt enable clear | software expectation that it is tested then; the clear-enable state at that point is software expectation for the code order, the read value is a software expectation |
| 19 (first context-switch handshake) | Seen only through the handler, after the enable word has it set; the enable is part of the saved and restored word. Nothing polls it. | unknown whether a poll without the enable shows it; inferred yes from the software mask |
| 28 (second handshake, HQ4 only) | Same as 19. HQ3 has no bit 28: its status mask is 23 bits (`0x7fffff`) and the second handshake is bit 6 (below) | unknown; inferred yes |

The Indigo2 handler tells the same story with a different bit for the second handshake. Sources it serves in order (HQ3, `MgrasGeneralInterrupt` in the IP28 `mgras.o`, 0x7a8c): bit 16 (release a semaphore, disable the bit; no status clear), bit 19 (clear and disable, release the first context-switch semaphore), bit 6 (clear and disable, release the semaphore at +1600 of the board record, after bit 19's at +1584), bit 10 (swap finish), bits 9, 13, 14 and 15 (the error sources, same masks as HQ4). Bits 28 and 29 of HQ4 (the second handshake, flow-control overflow) have no HQ3 counterpart. **Software expectation.** So the second-handshake source is bit 6 on HQ3 and bit 28 on HQ4 (**inferred** from the same handler role and the semaphore order).

The diagnostic's register test also shows the privileged flag word. It writes a walking one and a walking zero through all 25 bits (mask `0x1ffffff`) to the HQ3 flag set register, reads it back and compares, then clears with the paired clear register; it does the same for the user flag word after setting the flag-enable register to all 25 bits ("Enable all flags to be accessible by user" in the test's own comment). **Software expectation** as what the test does; that every one of bits 0 to 24 holds a host-written value is a **software expectation**. Bits 10 and 19 are inside the tested range, bit 28 is not. That the interrupt-enable register was actually zero during the test is not shown: the test writes 0 to the enable-clear register, which is a no-op if that register clears the bits written as ones, as `MgrasInitHQ`'s write of all ones to it suggests.

## The Indigo2 (HQ3) group against the Octane (HQ4) group

The same kernel routines on an Indigo2 (6.5.22 IP28 `mgras.a`) and on an Octane (6.5.30 IP30 `mgras.a`) touch the host interface in the same order. Aligning their accesses gives the table; values the two builds write to the same role are noted because they back the pairing. Offsets are from the board base, byte addressed.

| Role | HQ3 (Indigo2, GIO64) | HQ4 (Octane, XIO) | Why paired | Grade |
|---|---|---|---|---|
| configuration word | `0x050000` | `0x011000` | first store of `MgrasInitHQ`; the stall bit (bit 3) is set in both defaults; saved first by `MgrasCtxsw` | software expectation |
| bus word | `0x050114` | `0x011008` | both receive `0x765b900f` in `MgrasInitHQ`; saved by `MgrasCtxsw` | software expectation |
| status (privileged flags) | `0x050008` | `0x011020` | read first by `MgrasGeneralInterrupt` and `MgrasCtxsw` | software expectation as role |
| status clear | `0x05000c` | `0x011028` | written all ones by `MgrasInitHQ`; written per source by the handler | software expectation as role |
| flag enable (user-visible flags) | `0x050010` | `0x011030` | both receive `0x0011000f`; saved and restored by `MgrasCtxsw` | software expectation |
| flag enable clear | `0x050014` | `0x011038` | all ones at init and at the end of the switch | software expectation |
| interrupt enable | `0x050018` | `0x011040` | read by the handler; saved by the switch | software expectation as role |
| interrupt enable clear | `0x05001c` | `0x011048` | all ones at init; written per source by the handler | software expectation as role |
| level-2 enable and clear | none found | `0x011050`, `0x011058` | `MgrasFlushHQ3` uses the plain enable pair (`0x050018`, `0x05001c`) on HQ3 where HQ4 uses the level-2 pair | software expectation as absence in the routines read |
| command FIFO low-water level | `0x050024` | `0x040008` | both `0x14` in `MgrasInitHQ`; the write in `MgrasFlushHQ3` | software expectation |
| command FIFO high-water level | `0x050020` | `0x040000` | first threshold in each `MgrasInitHQ`; values differ (HQ4 `0x47`) | inferred |
| command FIFO delay | `0x050028` | `0x040010` | both `0x64` | software expectation |
| data FIFO high, low, delay | `0x05002c`, `0x050030`, `0x050034` (`0x28`, `0x14`, `0xfff`) | `0x040020`, `0x040028`, `0x040030` (`0x40`, `0x10`, 0) | same order in `MgrasInitHQ`; values differ. The Octane standalone diagnostic writes other values (`0x28`, `0x14`, `0x0a`); see [the FIFO thresholds](hq4-host-interface.md#fifo-thresholds) | inferred |
| buffer FIFO high, low, delay | `0x050108`, `0x05010c`, `0x050110` (6, 2, `0x8c`) | none found | written by HQ3's `MgrasInitHQ` only | software expectation as absence for HQ4 |
| context-switch trigger | `0x050050` | `0x130500` (`0x4fc`) | one store in each `MgrasCtxsw`; the HQ3 definition names it ([HQ3.h](../../devices/hq3/HQ3.h)) | inferred |
| privileged command port | `0x050080` | `0x130400` | [HQ3.h](../../devices/hq3/HQ3.h) and the kernel's control-command window | inferred |
| user command port | `0x070080` | `0x020400` (normal FIFO) | the X server's `sd` at +0x80 from +0x70000; OpenBSD's FIFO | inferred |
| user status | `0x070000` | `0x020000` | [HQ3.h](../../devices/hq3/HQ3.h) names `0x070000` the user status; the routines read here do not touch either | inferred |
| FIFO status | `0x070004` | `0x020008` | the level polls in `MgrasFlushHQ3Poll` and in the switch | software expectation |
| user flags | `0x070008` | `0x020010` | [HQ3.h](../../devices/hq3/HQ3.h) names `0x070008` the user flag set; the Octane swap scheduler tests `0x020010`; the HQ4 switch makes no such read, so this is by name | inferred |
| bus status | `0x070100` | `0x020100` | the HQ3 handler polls bit 6 of it; the HQ4 side is the display-bus room field; paired by HQ3.h's name for it | inferred |
| DMA busy | `0x070104` | `0x020200` | the same polls ahead of the context switch (six reads in each build) | software expectation as role |
| microcode RAM | `0x040000` | `0x050000` | the download routine's base (`lui 4` against `lui 5`) | software expectation |
| microcode program counter | `0x046000` | unknown | debug read in the Indigo2 kernel only | software expectation for HQ3 |

HQ3 differences that affect a model (software expectation from the IP28 routines):

- **Status read protocol.** `MgrasGeneralInterrupt` first reads `0x070100` until its bit 6 reads clear six times over (an unrolled loop) and then `0x070104` until its bit 0 reads clear, before it reads the status word. The HQ4 handler has no such wait. A model of HQ3 must make both bits clear when the display bus and the synchronising FIFO are idle.
- **Status width.** HQ3's handler masks with `0x7fffff`; the diagnostic's flag mask is 25 bits; the diagnostic's configuration-register mask is `0x7fff` for HQ3 and `0x3ffff` for HQ4. **Software expectation** as constants.
- **Swap.** The HQ3 buffer-swap path was not compared here; the XMAP offsets in it are the Indigo2's and [hq4-host-interface.md](hq4-host-interface.md#buffer-swap-command) says what is known.

If an Indigo2 host is ever wanted: it needs the HQ3 column above, the 23-bit status handler with bits 16, 19, 6, 10, 9, 13, 14, 15, the display-bus and FIFO waits ahead of the status read, and the XMAP, VC3 and DAC windows at their GIO offsets (`+0x60000` and above, [MGRAS.h](../../devices/mgras/MGRAS.h)). Nothing in the Octane or Origin builds exercises them.

## Implementer checklist

1. Origin host: reuse the Octane words with the Hub address and widget as inputs: `0x011068` = address low, `0x011060` = `0x20000000 | (widget << 24) | address[47:32]`, `0x011070` = vectors (retrace, general, low-water), window `0x30` and `0x38` as above. Put the Hub into its fire-and-forget mode for the board's widget before the first interrupt (the register is not identified).
2. Enable at start-up exactly the bits the kernel does (`0x3008a200` after writing all ones to `0x011048`), keep bit 10 off except around a swap.
3. Do not rely on a poll of status without the enable showing bits 19 and 28; use the interrupts, or poll `0x020010` for the flag bits the kernel's enable value `0x0011000f` covers (bits 3:0, 16, 20).
4. Indigo2: treat the table as a first draft; every "inferred" row needs a model run before it is trusted.

## Still unknown, and what would settle it

| Unknown | What would settle it |
|---|---|
| Whether a poll of the status word shows bits 19 and 28 with their enables clear | A read of `0x011020` across a context switch with the enable word cleared, on a board or model; or the host-interface program's flag-set code for the handshake once decoded |
| The Hub register that `hub_set_fire_n_forget` ORs bit 42 into, and the check at the top of the IP27 attach | The Hub register definitions (not held) matched to the literal-pool constants |
| The values in the vector word and Hub address words on a real boot | A Hub-side capture of the first interrupt; the Hub's interrupt allocator in the kernel image |
| Why HQ3's data-FIFO and buffer-FIFO values differ from HQ4's, and whether HQ4 has buffer-FIFO thresholds elsewhere | The chip descriptions (not held); the pairing of the `0x040040` and `0x040060` groups, which `MgrasCtxsw` writes on HQ4 |
| The HQ3 program counter's HQ4 address and whether it is readable | A read of the counter after the stall bit clears |
| Whether bit 6 on HQ3 and bit 28 on HQ4 are the same source | Same as the first row |
