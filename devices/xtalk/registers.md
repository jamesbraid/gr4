<!-- generated from devices/xtalk/registers.toml by defs-gen - do not edit, change the source -->
<!-- SPDX-License-Identifier: BSD-3-Clause -->
<!-- defs-gen 5 -->
<!-- input sha256 80cdf97282864670c7b556b92bf08b252c7b86535345b329204fbbc95348ff95 -->

# expected power-up values of the host interface's crosstalk

Expected power-up values of the crosstalk widget block on the Octane host interface.

Unit `xtalk`, macro prefix `XTALK`.
Default source: diagnostic program data.

Every item has a grade: established, inferred or unknown. A grade says how the item was derived from its source; it does not claim the item was measured on silicon.

## Words

| Word | Width | Grade | Source |
|---|---|---|---|
| `LLP_CONFIG` | 32 | established | IRIX kernel and standalone diagnostic sources |
| `WIDGET_CONTROL` | 32 | established | IRIX kernel and standalone diagnostic sources |
| `WIDGET_ERR_CMD` | 32 | established | IRIX kernel and standalone diagnostic sources |
| `WIDGET_ID` | 32 | established | IRIX kernel and standalone diagnostic sources |
| `WIDGET_INTDEST_UPPER` | 32 | established | IRIX kernel and standalone diagnostic sources |
| `WIDGET_STATUS` | 32 | established | IRIX kernel and standalone diagnostic sources |

### Word `LLP_CONFIG`

Link-layer configuration, window offset 0x4c. The crosstalk widget header in the IRIX kernel sources puts the retry limit in bits 25:16, the
null-packet timeout in bits 15:10 and the maximum burst in bits 9:0. The diagnostic's expected value sets a null
timeout of 6, a retry limit of 0x3ff and a maximum burst of 16.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 25:16 | `retry_limit` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 15:10 | `null_timeout` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 9:0 | `max_burst` | established |  | IRIX kernel and standalone diagnostic sources |  |

### Word `WIDGET_CONTROL`

Widget control word, window offset 0x24. Fields from the crosstalk widget header in the IRIX kernel sources: bad-packet force at bit 16, crossbar
credit count in bits 15:12, clear-receive-counter at bit 11, clear-transmit-counter at bit 10, system-endianness at
bit 9, maximum outstanding transactions in bits 8:4 and the widget number in bits 3:0. The diagnostic's expected
power-up value is 0x32f. The standalone graphics library saves this word when it finds the board and writes it back at reset; it and the kernel
make both accesses at window offset 0x20, the slot, not 0x24.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 16 | `force_bad_packet` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 15:12 | `crossbar_credit` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 11 | `clear_receive_count` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 10 | `clear_transmit_count` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 9 | `system_endian` | inferred |  | IRIX kernel and standalone diagnostic sources |  |
| 8:4 | `max_transactions` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 3:0 | `widget_number` | established |  | IRIX kernel and standalone diagnostic sources |  |

### Word `WIDGET_ERR_CMD`

Error command word, window offset 0x44: the command word of the first packet that caused an error. Fields from the
crosstalk widget header in the IRIX kernel sources: destination id bits 31:28, source id 27:24, packet type 23:20, transaction number 19:15,
coherent 14, data size 13:12, graphics-bandwidth-reservation 11, valid-byte-per-message 10, error 9, barrier 8.
The diagnostic expects 0 at power-up.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:28 | `destination_id` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 27:24 | `source_id` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 23:20 | `packet_type` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 19:15 | `transaction_number` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 14 | `coherent` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 13:12 | `data_size` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 11 | `bandwidth_reservation` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 10 | `valid_byte_per_message` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 9 | `error` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 8 | `barrier` | established |  | IRIX kernel and standalone diagnostic sources |  |

### Word `WIDGET_ID`

Widget identification word, the board's first word after the HQ revision word at window offset 0x04. The field split
is the crosstalk widget layout in the IRIX kernel sources: revision in bits 31:28, part number in bits 27:12,
manufacturer number in bits 11:1. The kernel and the standalone probe match this widget by part 0xc003 and
manufacturer 0x2aa (the HQ4 constants of that source). The expected value in the diagnostic's defaults table is
ID_EXPECT, which does not decompose to those two numbers under this layout; see the device page.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:28 | `revision` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 27:12 | `part` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 11:1 | `manufacturer` | established |  | IRIX kernel and standalone diagnostic sources |  |

### Word `WIDGET_INTDEST_UPPER`

Interrupt destination, upper word, window offset 0x34 in the widget header's layout (the kernel's stores for the HQ4
copy of the pair land at 0x30 and 0x38; see the host-interface page). Vector in bits 31:24, target widget in bits
19:16, address bits 47:32 in bits 15:0. That is the widget header's layout. The HQ4's own destination
register in its own register space is a separate register and packs the target widget in bits 27:24
(inferred, see the MGRAS page). The kernel builds the upper word it stores at 0x30 in the widget
header's layout and also sets bit 20, the address-error interrupt enable.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:24 | `vector` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 19:16 | `target_widget` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 15:0 | `address_high` | established |  | IRIX kernel and standalone diagnostic sources |  |

### Word `WIDGET_STATUS`

Widget status word, window offset 0x0c. The crosstalk widget header in the IRIX kernel sources puts the link-layer receive counter in bits
31:24, the transmit counter in bits 23:16 and the pending-request count in bits 4:0. The diagnostic expects 0 at
power-up.

| Bits | Field | Grade | Values | Source | Description |
|---|---|---|---|---|---|
| 31:24 | `llp_receive_count` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 23:16 | `llp_transmit_count` | established |  | IRIX kernel and standalone diagnostic sources |  |
| 4:0 | `pending` | established |  | IRIX kernel and standalone diagnostic sources |  |

## Constants

| Constant | Value | Grade | Source | Description |
|---|---|---|---|---|
| `CONTROL_EXPECT` | 0x32f | established | diagnostic program data | diagnostic |
| `ERR_ADDR_HI_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `ERR_ADDR_LO_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `ERR_CMD_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `ID_EXPECT` | 0xe001d55 | established | diagnostic program data | diagnostic |
| `INTR_DEST_HI_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `INTR_DEST_LO_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `LLP_CONFIG_EXPECT` | 0x3ff1810 | established | diagnostic program data | diagnostic |
| `REQ_TIMEOUT_EXPECT` | 0xfffff | established | diagnostic program data | diagnostic |
| `STATUS_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |
| `TARGET_FLUSH_EXPECT` | 0x0 | established | diagnostic program data | diagnostic |

## Test vectors

A vector is a value recorded from a source. An example only shows the layout.

| Target | Value | Kind | Decoded |
|---|---|---|---|
| `LLP_CONFIG` | 0x3ff1810 | vector | null_timeout=6, retry_limit=1023, max_burst=16 |
| `WIDGET_CONTROL` | 0x32f | vector | crossbar_credit=0, system_endian=1, max_transactions=18, widget_number=15 |
| `WIDGET_ID` | 0xc003555 | vector | revision=0, part=49155, manufacturer=682 |
