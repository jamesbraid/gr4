<!-- generated from devices/ge11/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 80fb71ffc9b420fb3e427374dd6202a60ed5ba6c7a9950f5ef9ceef703d65af5 -->

# geometry engine control registers for the Impact graphics subsystem

Geometry engine control registers of the Impact graphics subsystem.

Unit `ge11`, macro prefix `GE`.
Default source: driver and diagnostic readings.

Every item has a grade: established, observed, software expectation, inferred, approximation or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Address spaces

| Space | Offset unit | Description |
|---|---|---|
| ge11_regs | register index | register indexes, not host addresses; the engine-internal address of a register is 0x40000 + 4 * (index - 0xd000), inferred from the loader's stores to 0x40010 (index 0xd004) and 0x40038 (index 0xd00e); reached only through the engine's diagnostic address and data ports |

## Registers

| Register | Offset | Access | Width | Count | Space | Reset | Grade | Source |
|---|---|---|---|---|---|---|---|---|
| `exec_control` | 0xd000 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `breakpoint_pc` | 0xd001 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ramscan_control` | 0xd002 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `wsync_fifo_control` | 0xd003 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `diag_select` | 0xd004 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `enable_mask` | 0xd005 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo_tag_config` | 0xd006 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ucode_error` | 0xd007 | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo0_a_status` | 0xd008 | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo0_b_status` | 0xd009 | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo1_a_status` | 0xd00a | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo1_b_status` | 0xd00b | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo2_a_status` | 0xd00c | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo2_b_status` | 0xd00d | r | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |
| `ofifo_control` | 0xd00e | rw | 32 |  | ge11_regs | unknown | inferred | driver and diagnostic readings |

### Register `exec_control`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7 | `reset` | inferred |  | driver and diagnostic readings |  |
| 6 | `single_step` | inferred |  | driver and diagnostic readings |  |
| 5 | `breakpoint_enable` | inferred |  | driver and diagnostic readings |  |
| 4 | `latency3` | inferred |  | driver and diagnostic readings |  |
| 0 | `go` | inferred |  | driver and diagnostic readings |  |

### Register `breakpoint_pc`

### Register `ramscan_control`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 18 | `scan_mode` | inferred |  | driver and diagnostic readings |  |
| 17 | `fast_mode` | inferred |  | driver and diagnostic readings |  |

### Register `wsync_fifo_control`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 7:4 | `watermark` | inferred |  | driver and diagnostic readings |  |
| 0 | `disable` | inferred |  | driver and diagnostic readings |  |

### Register `diag_select`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 18 | `read_enable` | inferred |  | driver and diagnostic readings |  |
| 8 | `input_select` | inferred |  | driver and diagnostic readings |  |
| 5 | `breakpoint_stall` | inferred |  | driver and diagnostic readings |  |

### Register `enable_mask`

### Register `ofifo_tag_config`

### Register `ucode_error`

### Register `ofifo0_a_status`

### Register `ofifo0_b_status`

### Register `ofifo1_a_status`

### Register `ofifo1_b_status`

### Register `ofifo2_a_status`

### Register `ofifo2_b_status`

### Register `ofifo_control`

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 8 | `route_to_host_if` | inferred |  | driver and diagnostic readings |  |
| 7:1 | `watermark` | inferred |  | driver and diagnostic readings |  |
| 0 | `diag_mode` | inferred |  | driver and diagnostic readings |  |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `OFIFO_WATERMARK_DEFAULT` | 0x38 | inferred | driver and diagnostic readings |  |
| `UCODE_FILL_WORD` | 0xbaadcafe | software expectation | driver and diagnostic readings | each of the three words of a fill line in a ge11 image |
| `UCODE_IMAGE_LINES` | 0xe800 | software expectation | driver and diagnostic readings | lines in every ge11 image (712704 bytes); unused addresses hold three words 0xbaadcafe |
| `UCODE_LINE_BYTES` | 0xc | software expectation | driver and diagnostic readings | bytes in one line of a ge11 image: three big-endian words, W[31:0], W[63:32], then W[71:64] in the low byte |
| `UCODE_LOAD_ADDRESS` | 0x200000 | software expectation | driver and diagnostic readings | value the loader writes to the engine address port to select the program memory before the first line; read from the kernel download routines (software expectation); see software/ucode/microcode-files.md |
| `UCODE_START_DIAG_SELECT_DATA` | 0x100 | software expectation | driver and diagnostic readings | data-port word written after the address 0x40010 (diag_select) when starting the engine |
| `UCODE_START_TRIM` | 0x9b61 | software expectation | driver and diagnostic readings | data-port word written after the address 0x40018 (ofifo_tag_config here; the name cram trim is source-derived) when the download routine's sixth argument is zero, which the shipped caller passes for an engine revision of 2 or lower; meaning unknown |
| `UCODE_START_TRIM_REV_ABOVE_2` | 0x493 | software expectation | driver and diagnostic readings | the same word when the download routine's sixth argument is nonzero; the shipped caller sets that argument to whether the engine revision is above 2 |
| `UCODE_VERIFY_END_DATA` | 0xd0 | software expectation | driver and diagnostic readings | data-port word written after the address 0x40038 to leave diagnostic mode |
| `UCODE_VERIFY_MODE_DATA` | 0xd1 | software expectation | driver and diagnostic readings | data-port word written after the address 0x40038 to enter diagnostic mode for the verify: bit 0 diagnostic mode, bits 7:1 watermark 0x68 |

## Test vectors

A vector is a value recorded from a source. An example only shows the layout.

| Target | Value | Kind | Decoded |
|---|---|---|---|
| `exec_control` | 0x71 | example | go=1, latency3=1, breakpoint_enable=1, single_step=1, reset=0 |
| `exec_control` | 0xc1 | example | go=1, latency3=0, breakpoint_enable=0, single_step=1, reset=1 |
| `ofifo_control` | 0x70 | example | diag_mode=0, watermark=56 |
