# Readings: `usr/gfx/MGRAS/HQ3/ge11dump.HQ3`

One entry per routine, filed here from the reading batches by binary.

### `hw_release_pipe` in `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` at 0x409114

**Established.** Ends the dump program's claim on the board. Unless `simTest` is set it issues ioctl `0x6d670008` (the program's error text calls it `MGRAS_DEBUG_GE11_END`) on the graphics device with a null argument (0x40914c); a negative result prints that text and exits with status 1. It then clears the program's held flag (0x40919c).

### `hw_acquire_pipe` in `usr/gfx/MGRAS/HQ3/ge11dump.HQ3` at 0x4091b0

**Established.** Takes the claim before the dump. With `simTest` set it only writes `-1` to the mapped board at offsets `0x062408` and `0x050008` (0x4091ec, 0x409200). Otherwise it issues ioctl `0x6d670007` (`MGRAS_DEBUG_GE11_BEGIN` in the error text) with a null argument; on failure it prints the text, calls `hw_release_pipe` and exits 1, and on success sets the held flag to 1 (0x40927c). In the 6.5.22 IP30 `MgrasPrivate` both requests return 0 without calling anything, so on that kernel the claim locks nothing.
