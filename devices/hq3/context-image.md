# HQ3 context image: bank words and flags

Also searched as: context image, `MgrasValidateBanks`, bank-validation command, draw-surface descriptor, context
word 1 bit 26, host-interface context switch, `hq3ctxsw`.

What the kernel writes into words 1, 16 and 17 of a context image, and what is still unread. The word layout is in
[HQ3.h](HQ3.h); the visual and texture words are on [the visual and texture words page](../../software/opengl/visual-texture-and-context-words.md).

The questions were word 1 bits 26 and 28, and words 16 and 17 (`HQ3.h`). Settled for bit 26 and words 16-17; bit 28 narrowed. The bank-validation routine (`mgras.o`, `MgrasValidateBanks`, text offset 0x3390) writes the inverse of one field of each of the context's two draw-surface descriptors into image words 16 and 17 and sets bit 26 of word 1, for an image that is not currently loaded. When the context is loaded it sends the same two values as the arguments of the bank-validation command instead. So bit 26 means "bank words changed" and words 16-17 are the bank pair (software expectation: the kernel code and flag names); that the pair names the front and back bank the next frame draws rests on the command's name and use (inferred). The old note that words 18-39 mark bit 26 is withdrawn: bit 27 is the flag for those words, in the code that copies the X server's raster state in. Bit 28 is set in the image of the kernel's own context at creation, with bit 31 (`mgras.o` context setup); a text search of the decompiled kernel objects finds no mask of that bit, so its reader is the load microcode (inferred; a shift-and-sign test would not show in a text search).

**Unknown.** What reads bit 28. A load of the kernel's own image with bit 28 cleared, compared with the original, or
a read of the load phase of the host-interface program for the image bits it branches on, would settle it.
