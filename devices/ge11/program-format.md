# GE11 microcode word: what the shipped images show

This page records what the shipped GE11 microcode images show about the
72-bit instruction word. The images are the InfiniteReality and MGRAS geometry
programs that IRIX loads into the engine: `usr/gfx/ucode/MG/mgras_ge.hex` for MGRAS
and `usr/gfx/ucode/KONA/ge.hex` with its `ge_symbols` table for InfiniteReality
(the second file is in the InfiniteReality workspace's tree, not this one).
The figures below were recomputed from those two files, except where one names the 6.5.30 MGRAS
program: only the six base-set MGRAS programs are held in this workspace, so those figures cannot be rechecked here. Every fact here is a
measurement about those files, or a reading of one, unless it says otherwise.
Nothing here says what an instruction computes.

Also searched as: GE11 instruction word, 72-bit microcode word, opcode field, `ge.hex`, `mgras_ge.hex`, microcode ISA, `ge_symbols`.

This page holds no register facts. Register offsets and fields are in
[devices/ge11/registers.toml](registers.toml). The 12-byte file record and the listing
format are described in [GE11.h](GE11.h), and this page does not repeat them.
The shipped routine symbol table was used for its addresses only. No symbol
name is reproduced here.

Grades follow the legend in [AGENTS.md](../../AGENTS.md). **Established** means
read directly from a shipped file and reproducible from it. **Inferred** means
a reading the files support but do not force. **Unknown** means the files do
not decide.

## Shared word across the two families

- **Established.** The InfiniteReality and MGRAS programs use one instruction
  word. Across the 72
  word bits, the per-bit set frequency agrees between the families at r = 0.988,
  with a largest single-bit difference of 0.080. The adjacent-bit coupling
  agrees at r = 0.83, and 7 of the 10 strongest couplings are shared.
- **Established.** The opcode-like values in use match closely: 167 values on
  InfiniteReality, 169 on MGRAS, 158 of them common to both.

## Field map

| Bits | Grade | What the image shows |
|---|---|---|
| 64..71 | Established for the measurement; inferred as an opcode | Knowing these eight bits removes 20.42 of the 53.81 bits of entropy in bits 0..63. Of 256 possible values, 167 occur. Five values cover 55.5% of the nonzero words and 38 cover 90.3%. No single bit in 0..63 is a pure extension of this field. The opcode reading conflicts with `GE11.h`; the per-layout reading below supersedes it as a decoder boundary ([conflicts](#conflicts-with-ge11h)). |
| 56..63 | Inferred | Within one opcode class, exactly one of these eight bits is set in 97.8% of the class's words. Read as a transfer-mode or unit selector. |
| 44..55 | Inferred | One coupled block, with neighbouring bits tied together at every join inside it. In two of the three address-carrying classes, one bit in this block separates words that carry a usable address from words whose low field is zero, with no exceptions. In a third class the whole block takes only 8 of its 4096 values across 1061 words, which reads as an instruction identity rather than an operand. |
| 16..43 | Unknown | No boundary inside this range is pinned by adjacent-bit coupling, by conditional entropy, or by any operand-shape test tried. |
| 0..15 | Established for the correspondence; inferred as a program-counter target | In the mode-selected words of the three address-carrying classes, the field names a labeled routine entry in the program's own word index space. |

### The 16-bit address correspondence

- **Established.** Widening the low field one bit at a time and counting the
  distinct labeled entries it reaches, the count stops growing at 16 bits. The
  program's index space is 62973 words, and a 16th bit is needed to reach its
  top. A 17th bit adds no entries.
- **Established.** The correspondence survives a displacement control. Shifting
  every symbol-table address by one constant, over 520 displacements from -256
  to +256 plus eight larger ones, never beats the true offset in the three
  classes. The z-scores are 36.9, 43.6 and 33.9. The same control run against
  an index the image marks itself (section starts, padding and a rank-12 word)
  gives z-scores of 11.8 to 13.8 and needs no symbol table.
- **Inferred.** That the hardware loads this value into a program counter. No
  file can show a value reaching the sequencer.

## Control flow

The per-layout reading near the end of this page (calls are group 0, returns are indirect transfers in groups 4 and 5, the end of a command is an indirect transfer in group 31) supersedes the rank-based roles below where they differ.

- **Inferred at most.** Classes here are named by frequency rank, the most
  common being rank 1. The static statistics suggest these roles: call for the
  address-carrying words of rank 8; jump, conditional branch and no transfer
  for three groups within rank 1 (the mode-selected words, the near-mode words,
  and the largest mode group, whose low field reads as a uniform number); return
  for rank 12. Rank 3 fits no single predicate and stays unknown. None of these
  is confirmed.
- **Established negative.** A sequencing-only interpreter built on those roles
  reached 872 of the 45641 nonzero words (1.9%) when run from the first word of
  each section, with zero words falling through. It reached 55 of the 1025
  labeled entries. The roles as stated do not reproduce the routine structure.
  The sequencer reading that `GE11.h` gives (transfers take effect after four
  delay words, returns after eight) is not tested by this run.
- **Inferred.** All-zero words do not end sequencing. Taking an extent as a symbol address up
  to the next one, 17332 of the 62973 words are all zero, and 836 of the 1025
  extents hold at least one. This depends on the symbol table's labels marking
  routine starts.
- **Unknown.** What a zero word does. Before a labeled entry, the number of zero
  words is 0 (518 entries), 1 (139), 2 (31), 3 (196), 4 (59), 5 (6), 6 (4), 7 (25)
  and 8 (46). The reason runs of three and eight are common is not known.
- **Open test, not run.** Whether a rank-1 word followed by exactly three zero
  words is a return that takes effect after those three words. The image
  supports this only as a lead. It is not a fact.

## Integer and address arithmetic

The IRIX 6.5.7 IDE graphics diagnostic checks two results on the geometry engine. **established** as software expectations, because the diagnostic fails a board that differs:

- The integer add saturates at the signed limit: 0x7fffffff + 0x7fffffff gives 0x7fffffff.
- The address unit adds 18-bit values and wraps in them: 0x3fffe + 2 gives 0, and 0x3ffff + 0x3ffff gives 0x3fffe in the low 18 bits.

## Unknown and out of scope

- **Unknown.** Arithmetic semantics. No operation's effect is established by
  these files. Searched the kernel's and library's download routines, the IRIX 6.5.7 diagnostic's geometry-engine tests and
  design notes, and the OCTANE Technical Report: none states what an opcode does, and the diagnostic's only microcode is a
  precompiled hex image with a symbol table but no assembler or listing. Would be settled by running a module of a shipped image on a board
  (or an instruction-set model checked against one) with operands of known answer, or by an instruction-set description.
- **Unknown.** The operand field, bits 16..43.
- **Established negative.** No contiguous three-bit field selects one of three
  cores in the way a three-core layout would suggest. Within the largest class,
  46 of the 62 three-bit windows use all eight of their values. How per-core
  selection is encoded is unknown.
- **Established negative.** No contiguous field in the word is bounded at 2559,
  so no field addresses a 2560-word working memory the way a window would. The
  size of the working memory is not settled by these files; see the conflict
  below.
- **Established negative, with the windows.** Taking the 6.5.30 InfiniteReality program's classes by frequency (re-measured
  for this page over the 45,641 non-zero words): in the largest class (9,518 words) no twelve-bit window has a maximum
  below 2,560. The closest by fit, bits 43..54, has all but one word of the class under 2,560 and still reaches 3,836
  (168 distinct values). In the second-largest class (7,136 words) bits 43..54 and bits 32..43 are bounded, at maxima of
  2,066 and 2,344, but take only 91 and 89 distinct values, which is not a pointer exercising a memory. In the third class
  (3,106 words) bits 51..62 and 50..61 are bounded too, at 2,192 and 2,464 with 34 and 35 distinct values. A bounded window
  with that few values is part of the instruction's identity, not an address into a 2,560-word memory.
- **Established negative.** In the largest class 46 of the 62 three-bit windows use all eight values, and 40 of 62 in the
  second class; the one-hot field is eight bits wide (bits 56..63 in the third class, above), not three.
- **Control-flow interpreter on the MGRAS image.** The analysis ran the sequencing interpreter on the MGRAS program
  with its entry-like indices standing in for labels and reports that it fails the same way as on InfiniteReality; for rank 3,
  reading its address-carrying words as not a transfer gave the fewest violations on both families, a conditional call the
  next fewest and a call or a jump more. The margins are small, so rank 3 stays unknown. Not re-run for this page.

## Measurements behind the field map and control-flow readings

All figures are measurements of the shipped 6.5.30 InfiniteReality program (45,641 non-zero words, 62,973-word index space,
1,025 distinct labelled entries) unless a row says MGRAS; each is a statistic about the file, so it is **established** as a
measurement, while the role it suggests keeps the grade stated in the tables above. Classes are named by frequency rank, not
value, because a field value read from a program is payload.

**Container extras.** The 6.5-base copy is 1,276,437 bytes with its second section 608,352 bytes long and the terminating tag at
offset 755,808; the 6.5.30 image's terminating tag has offset field 755,676. The three regions the loader never reads hold 516,448
bytes (24.7% printable, 5.47 bits of byte entropy), 286 bytes (25.2%, 6.70 bits) and 8,618 bytes (98.3%, 4.77 bits). For the 6.5.30 image the 44-byte header and the five regions of 69, 750,276, 516,448, 286 and 8,618 bytes sum to 1,275,741, the file size; region 2 is the two sections (142,032 and 608,220 bytes) and three 8-byte tags, the last a zero-length terminator.
Both section lengths divide by 12 (142,032 / 12 = 11,836 and 608,220 / 12 = 50,685; 62,521 records in all), and the sections start
at word indices 0 and 12,288, leaving a declared 452-word hole that the loader's staging accumulator does not reproduce. Of the
62,521 words 16,880 (27.0%) are all zero and 24,752 are distinct. The record layout was recovered by computing agreement between
each of the 96 record bit positions and 72 listing bits over all aligned pairs: every listing bit has exactly one record bit at
1.0000 and the 24 unmatched record positions are never set. The symbol table has 1,100 rows (1,025 distinct values spanning 0 to
62,851 on 6.5.30 and 0 to 62,862 on 6.5-base), and all 1,100 land on a record boundary, none in the hole.

**Opcode-like field, bits 64..71.** Knowing the byte removes 20.42 of the 53.81 bits of entropy of bits 0..63 (33.39 bits remain),
against 0.26 bits for a control that shuffles the eight columns, an enrichment of 77 times; it takes 167 of 256 values, five cover
55.5% of the non-zero words and 38 cover 90.3%. No bit's conditional entropy falls below 0.10 and only bit 61 (0.248) below 0.25,
so no bit is a pure opcode extension; bits 0..11 keep conditional entropy between 0.629 and 0.806, the highest sustained run, and
only 6 of the 52 bits above them clear 0.60. Classes with 1,024 words or more vary a mean of 63.2 of the 64 non-opcode bits.
Bits 56..63 are eight-way one-hot within a class (exactly one bit set in 97.8% of that class's 3,106 words, 23 distinct values);
bits 44..55 are coupled at every join with medians from 0.048 to 0.288 bits and are the only such block.

**Address field, widths.** Widening the low field from 12 to 18 bits, the number of distinct labelled entries reached for the three
address-carrying classes is 51, 71, 84, 121, 226, 226, 226; 35, 45, 53, 75, 153, 151, 151; and 37, 40, 47, 60, 88, 87, 87. Shifting
the symbol table by constants never beat the true offset (520 displacements from -256 to +256 plus eight larger): z = 36.9, 43.6 and
33.9, and 42.4, 39.8 and 32.4 for displacements of 64 or less. The image's own marker (an index that opens a section, follows padding
or follows a rank-12 word; 7,391 indices, 11.7% of the space) gives z = 13.8, 11.8 and 11.9 without a symbol table.

**Control-flow classes (static evidence).**

| Rank | Words | Evidence |
|---|---:|---|
| 8, call | 1,061 | a two-bit predicate chosen from the image's own marker selects 182 of its 386 address-carrying words; 74.7% of their destinations are labelled entries against 39.9% for the class; each of the 182 is followed by code reachable by no other edge; none of its targets is local |
| 1, jump (mode-selected words) | 9,518 | a two-bit predicate selects 156 of 4,319 address-carrying words; 100.0% of destinations are labelled entries against 13.5% for the class; followed by padding 53.2% of the time against 14.4% for the program (not independent evidence of a terminator, see below) |
| 1, conditional branch (near modes) | about 1,000 | grouped by bits 56..63, four values have targets within 64 indices 41.5%, 32.6%, 21.3% and 12.9% of the time; the largest group's local targets run 74 forward and 104 backward, median distance 25 |
| 1, not a transfer | 3,197 | low bits have a median target distance of 39,994 in a 62,973-word space and land on a labelled entry 2.0% of the time (**established negative**: a uniform 16-bit number) |
| 12, return | 714 | the opcode most enriched as the last real word before a labelled entry (9.1% of predecessors against 1.56% of the program); 13.0% of its words have a labelled entry as next non-zero word against 2.4% for a random word; 697 of 714 hold a low field past the end of the program; it accounts for 93 of 1,023 predecessors |
| 3 | 3,106 | targets enriched at z = 43.6; 97.9% followed by ordinary code; no one- or two-bit predicate separates its address-carrying words (best 0.263 against 0.206): **unknown** |

**Partition and boundaries.** Reading the low field as an edge in every word gives 1,964 inferred routine starts, 413 on a label:
precision 0.210, recall 0.403, against a random control of 0.022; a destination the table names follows padding 64.3% of the time,
one it does not name 20.5%, against 14.8% for a random non-zero word, and edges from the two section starts reach 29.7% of the
program against 75.4% when the same values are dealt to other carrying words. Restricted to the mode-selected words of ranks 1 and
8 (337 edges instead of 6,261) the partition gives 178 starts, 150 on a label: precision 0.843, recall 0.146. A labelled entry is
almost never all zero (5 of 1,025, against 27.0% of the program); the word before one is all zero 49.4% of the time (505 of 1,023)
against 28.9% for a random sample. Of the 1,025 entries, one is at word 0 and one (12,288, the second section's start) follows the declared hole, so 1,023 have a listed predecessor; both the 505 and the counts below use those 1,023 (recomputed from the 6.5.30 `ge.hex` and `ge_symbols`). Zero-run lengths before an entry (518 none, 138 one, 31 two, 196 three, 59 four, 6 five, 4 six, 25
seven, 46 eight) are as listed above.

**All-zero words are not terminators** (**established negative**). Counting words inside labelled extents (from a label up to the
zero run, if any, directly before the next label) rather than whole-index extents: 15,258 of 60,899 are all zero and 749 of the
1,025 extents hold at least one in their interior (the whole-index count above is 17,332 of 62,973 and 836 of 1,025; the two
differ only in where an extent is taken to end). Across the 85 opcode classes of 30 words or more the rate at which a zero word
follows ranges from 0 to 40.3% against 14.7% for the program; the return class sits at 7.4%.

**Control-flow interpreter** (sequencing only: call pushes and transfers, jump transfers, conditional branch takes both arms, return
pops, other words fall through). From the first word of each section with zero words falling through it reaches 872 of 45,641
non-zero words (1.9%) and 55 of 1,025 labelled entries; with zero words ending a path it reaches 4 words. Destinations that execution
reaches land on labelled entries at precision 0.625 (zero words stopping a path) and 0.374 (falling through), against displaced-table
means of 0.022 and 0.017 (z = 42.5 and 53.2). Routine ends do not hold: z between 0.2 and 1.2 for every measure, with 30 to 220 of
520 displacements at or above the truth; with zero words falling through, 817 of 1,020 labelled walks run into another label before a
return, and 739 of 1,025 extents contain neither a return-class word nor a jump-rule word. The stack never grows without bound but
underflows (both section starts reach a return with nothing pushed; 962 labelled routines reach a return no decoded call leads to).
Treating rank 3 as not a transfer gives the fewest violations on both families; the margin is small, so it stays unknown. Delaying
the roles by one to four words (words between executed or skipped, returns immediate or delayed) does not improve routine ends over
a displaced table (z 0.2 to 1.5 against 520 tables).

**Lead for a delayed return** (**inferred**). A rank-1 word from the 3,197 group (bits 56..63 at the class's most common value) is
the last word before a labelled entry 152 times of 371 when exactly three all-zero words follow it, against 174 of 5,330 when none
do; 152 of the 196 entries preceded by exactly three zero words have one. A rank-1 word with the third most common value followed by
exactly eight zero words precedes a labelled entry 27 times of 61. No jump-rule word is the last non-zero word before any labelled
entry. Reading it as a return that takes effect after those words is untested: it would be settled if giving that word the role
beats the displaced-table control above z = 3 (the rule was read off the true labels, so that control is the whole test, and MGRAS
cannot serve as a hold-out because its only marker follows padding by construction).

**MGRAS program.** The loaded image is flat: 712,704 bytes, 59,392 records of 12 bytes, of which 54,472 (6.5.30) and 54,335
(6.5-base) carry no pad bits and are program words. Reconstruction from the listing has 0 mismatches in both; the constant-bit map
is identical to InfiniteReality's (the same 24 constant-zero positions, no constant-one position). Against InfiniteReality: per-bit set
fractions r = 0.9880 (largest difference 0.0656); 168 opcode values against 167 with 157 shared (the six base-set programs held here give 169 values each, the count in the first section, so which program the 168 and 157 were measured on is not recorded); opcode frequency r = 0.9844 and
rank over shared values r = 0.9356; conditional entropy per bit r = 0.9699 (sums 33.15 against 33.39, largest difference 0.122 at bit
12); adjacent-bit coupling r = 0.8312 with 7 of the 10 strongest joins shared. The three address-carrying classes sit at 2.66, 3.67 and
2.52 times the image's entry marker on 6.5.30 (2.62, 3.71 and 2.75 on 6.5-base) with every other class between 0.5 and 1.7. The jump
predicate chosen on InfiniteReality selects 114 of 4,040 address-carrying words at marker rate 0.842 (0.162 for the class, base rate
0.115; 7.3 times; 112 words at 0.857 on 6.5-base); the call predicate selects 171 of 321 at 0.386 against 0.262; the unresolved
class's predicate selects 601 of 1,340 at 0.191 against 0.205 and fails, as on InfiniteReality; the bits 56..63 grouping reproduces
with groups of 479, 239 and 96 words at within-64 rates 0.305, 0.280 and 0.135 and a group of 84 at 0.012. The second InfiniteReality
program is a near-copy and replicates nothing. **Unknown:** 4,920 records on 6.5.30 and 5,057 on 6.5-base set the pad bits and fall
outside the listing's coverage (none zero, a scattered set of 33 constant positions).

**Build-intermediate form.** The diagnostic and build-intermediate images use the same container at 32 bytes per listing word; their
record indices align with their listings, but only 3 of 256 record bit positions have an exact listing counterpart on the
InfiniteReality diagnostic image and 1 of 256 on the MGRAS intermediate (against 72 of 96 for a loaded program), so the record carries
the same words plus another 184 bits, or a different encoding: **unknown**.

**Per-layout reading.** The `ge.u` records decode the same words by layout (bits 67-70 select one of 15 layouts, bits 62-66 are a
5-bit operand field in most, bit 71 a separate bit in every layout, layout 14 an 18-bit sign-extended immediate in bits 0-17 and
layout 15 a 32-bit immediate in bits 0-31) and decode operations, conditions, transfers and special registers, checked against the IR
diagnostic's expected results and the IMPACT GE11 diagnostic built from the same test source. In that reading no fixed byte is the
opcode; calls are group 0, returns are indirect transfers in groups 4 and 5, and the end of a command is an indirect transfer in
group 31. The two diagnostic programs hold 931 identical words, so the MGRAS and InfiniteReality programs sharing one word is
**established**. Where role readings differ from the measurements above, the per-layout reading supersedes them; the entropy
measurements stand.

**Checks a consumer of this format should make** (software expectations for a loader): refuse a container whose region chain does not
close on the file size, whose section body runs past the declared stream, whose stream lacks a zero-length terminator or whose first
length field is not 44; recover the record width from the container's own arithmetic and refuse a file satisfying no known width;
report a record with pad bits set as not a program word; pass bytes to the device verbatim and in order, four at a time; and do not
treat an address field of zero as a transfer destination without other evidence.

## Conflicts with GE11.h

These are not resolved here. `GE11.h` remains the reading this repository
ships, and this page does not change it.

- **Form and thread fields.** `GE11.h` gives W[70:67] as a form selector with 15
  layouts and W[71] as a thread bit, both established by wiring (each decoded-record
  field equals a W bit in every word of a form). The field map above reads bits 64..71
  as one opcode byte. Both fit the entropy figures but cannot both be the decoder's
  field boundaries. The byte's statistics stand as measurements; as a decoder
  boundary the per-layout reading (the `ge.u` paragraph above) supersedes the opcode
  label, because only that reading has wiring evidence.
- **Address width.** `GE11.h` gives an 18-bit immediate in bits 0..17 for form
  14. The 16-bit correspondence above applies to the mode-selected words of the
  three address-carrying classes. Both may hold for different layouts.
- **Working memory size.** `GE11.h` gives the working RAM as 2,048 words, without a
  source. A published architecture description used in the source analysis gives
  2,560 words; it is not held here, and the OCTANE Technical Report (section 4.2.2)
  gives no memory sizes. The image files cannot settle the size. Treat 2,048 as the
  repository's unsourced value and 2,560 as secondary; the largest working-memory
  address a shipped program uses, or the IDE diagnostic's working-memory test range,
  would settle it.
