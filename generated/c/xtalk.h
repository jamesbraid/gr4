/* generated from devices/xtalk/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 91a5e57e9ff9813078368e1d2860dfcc709ce760941f84abb0f65cb2ba68a4c0 */
/* expected power-up values of the host interface's crosstalk */
#ifndef XTALK_GEN_H
#define XTALK_GEN_H

#include <stdint.h>


/*
 * Link-layer configuration, window offset 0x4c. The crosstalk widget header in
 * the IRIX kernel sources puts the retry limit in bits 25:16, the
 * null-packet timeout in bits 15:10 and the maximum burst in bits 9:0. The
 * diagnostic's expected value sets a null
 * timeout of 6, a retry limit of 0x3ff and a maximum burst of 16.
 */
/* word LLP_CONFIG: 32 bits */
/* software expectation */
#define XTALK_LLP_CONFIG_WIDTH                       32
/* software expectation */
#define XTALK_LLP_CONFIG_RETRY_LIMIT_SHIFT           16
#define XTALK_LLP_CONFIG_RETRY_LIMIT_MASK            0x3ffu
#define XTALK_LLP_CONFIG_RETRY_LIMIT_INPLACE (XTALK_LLP_CONFIG_RETRY_LIMIT_MASK << XTALK_LLP_CONFIG_RETRY_LIMIT_SHIFT)
/* software expectation */
#define XTALK_LLP_CONFIG_NULL_TIMEOUT_SHIFT          10
#define XTALK_LLP_CONFIG_NULL_TIMEOUT_MASK           0x3fu
#define XTALK_LLP_CONFIG_NULL_TIMEOUT_INPLACE (XTALK_LLP_CONFIG_NULL_TIMEOUT_MASK << XTALK_LLP_CONFIG_NULL_TIMEOUT_SHIFT)
/* software expectation */
#define XTALK_LLP_CONFIG_MAX_BURST_SHIFT             0
#define XTALK_LLP_CONFIG_MAX_BURST_MASK              0x3ffu
#define XTALK_LLP_CONFIG_MAX_BURST_INPLACE (XTALK_LLP_CONFIG_MAX_BURST_MASK << XTALK_LLP_CONFIG_MAX_BURST_SHIFT)

/*
 * Widget control word, window offset 0x24. Fields from the crosstalk widget
 * header in the IRIX kernel sources: bad-packet force at bit 16, crossbar
 * credit count in bits 15:12, clear-receive-counter at bit 11,
 * clear-transmit-counter at bit 10, system-endianness at
 * bit 9, maximum outstanding transactions in bits 8:4 and the widget number in
 * bits 3:0. The diagnostic's expected
 * power-up value is 0x32f. The standalone graphics library saves this word when
 * it finds the board and writes it back at reset.
 */
/* word WIDGET_CONTROL: 32 bits */
/* software expectation */
#define XTALK_WIDGET_CONTROL_WIDTH                   32
/* software expectation */
#define XTALK_WIDGET_CONTROL_FORCE_BAD_PACKET_SHIFT  16
#define XTALK_WIDGET_CONTROL_FORCE_BAD_PACKET_MASK   0x1u
#define XTALK_WIDGET_CONTROL_FORCE_BAD_PACKET_INPLACE (XTALK_WIDGET_CONTROL_FORCE_BAD_PACKET_MASK << XTALK_WIDGET_CONTROL_FORCE_BAD_PACKET_SHIFT)
/* software expectation */
#define XTALK_WIDGET_CONTROL_CROSSBAR_CREDIT_SHIFT   12
#define XTALK_WIDGET_CONTROL_CROSSBAR_CREDIT_MASK    0xfu
#define XTALK_WIDGET_CONTROL_CROSSBAR_CREDIT_INPLACE (XTALK_WIDGET_CONTROL_CROSSBAR_CREDIT_MASK << XTALK_WIDGET_CONTROL_CROSSBAR_CREDIT_SHIFT)
/* software expectation */
#define XTALK_WIDGET_CONTROL_CLEAR_RECEIVE_COUNT_SHIFT 11
#define XTALK_WIDGET_CONTROL_CLEAR_RECEIVE_COUNT_MASK 0x1u
#define XTALK_WIDGET_CONTROL_CLEAR_RECEIVE_COUNT_INPLACE (XTALK_WIDGET_CONTROL_CLEAR_RECEIVE_COUNT_MASK << XTALK_WIDGET_CONTROL_CLEAR_RECEIVE_COUNT_SHIFT)
/* software expectation */
#define XTALK_WIDGET_CONTROL_CLEAR_TRANSMIT_COUNT_SHIFT 10
#define XTALK_WIDGET_CONTROL_CLEAR_TRANSMIT_COUNT_MASK 0x1u
#define XTALK_WIDGET_CONTROL_CLEAR_TRANSMIT_COUNT_INPLACE (XTALK_WIDGET_CONTROL_CLEAR_TRANSMIT_COUNT_MASK << XTALK_WIDGET_CONTROL_CLEAR_TRANSMIT_COUNT_SHIFT)
#define XTALK_WIDGET_CONTROL_SYSTEM_ENDIAN_SHIFT     9 /* inferred */
#define XTALK_WIDGET_CONTROL_SYSTEM_ENDIAN_MASK      0x1u
#define XTALK_WIDGET_CONTROL_SYSTEM_ENDIAN_INPLACE (XTALK_WIDGET_CONTROL_SYSTEM_ENDIAN_MASK << XTALK_WIDGET_CONTROL_SYSTEM_ENDIAN_SHIFT)
/* software expectation */
#define XTALK_WIDGET_CONTROL_MAX_TRANSACTIONS_SHIFT  4
#define XTALK_WIDGET_CONTROL_MAX_TRANSACTIONS_MASK   0x1fu
#define XTALK_WIDGET_CONTROL_MAX_TRANSACTIONS_INPLACE (XTALK_WIDGET_CONTROL_MAX_TRANSACTIONS_MASK << XTALK_WIDGET_CONTROL_MAX_TRANSACTIONS_SHIFT)
/* software expectation */
#define XTALK_WIDGET_CONTROL_WIDGET_NUMBER_SHIFT     0
#define XTALK_WIDGET_CONTROL_WIDGET_NUMBER_MASK      0xfu
#define XTALK_WIDGET_CONTROL_WIDGET_NUMBER_INPLACE (XTALK_WIDGET_CONTROL_WIDGET_NUMBER_MASK << XTALK_WIDGET_CONTROL_WIDGET_NUMBER_SHIFT)

/*
 * Error command word, window offset 0x44: the command word of the first packet
 * that caused an error. Fields from the
 * crosstalk widget header in the IRIX kernel sources: destination id bits
 * 31:28, source id 27:24, packet type 23:20, transaction number 19:15,
 * coherent 14, data size 13:12, graphics-bandwidth-reservation 11,
 * valid-byte-per-message 10, error 9, barrier 8.
 * The diagnostic expects 0 at power-up.
 */
/* word WIDGET_ERR_CMD: 32 bits */
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_WIDTH                   32
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_DESTINATION_ID_SHIFT    28
#define XTALK_WIDGET_ERR_CMD_DESTINATION_ID_MASK     0xfu
#define XTALK_WIDGET_ERR_CMD_DESTINATION_ID_INPLACE (XTALK_WIDGET_ERR_CMD_DESTINATION_ID_MASK << XTALK_WIDGET_ERR_CMD_DESTINATION_ID_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_SOURCE_ID_SHIFT         24
#define XTALK_WIDGET_ERR_CMD_SOURCE_ID_MASK          0xfu
#define XTALK_WIDGET_ERR_CMD_SOURCE_ID_INPLACE (XTALK_WIDGET_ERR_CMD_SOURCE_ID_MASK << XTALK_WIDGET_ERR_CMD_SOURCE_ID_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_PACKET_TYPE_SHIFT       20
#define XTALK_WIDGET_ERR_CMD_PACKET_TYPE_MASK        0xfu
#define XTALK_WIDGET_ERR_CMD_PACKET_TYPE_INPLACE (XTALK_WIDGET_ERR_CMD_PACKET_TYPE_MASK << XTALK_WIDGET_ERR_CMD_PACKET_TYPE_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_TRANSACTION_NUMBER_SHIFT 15
#define XTALK_WIDGET_ERR_CMD_TRANSACTION_NUMBER_MASK 0x1fu
#define XTALK_WIDGET_ERR_CMD_TRANSACTION_NUMBER_INPLACE (XTALK_WIDGET_ERR_CMD_TRANSACTION_NUMBER_MASK << XTALK_WIDGET_ERR_CMD_TRANSACTION_NUMBER_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_COHERENT_SHIFT          14
#define XTALK_WIDGET_ERR_CMD_COHERENT_MASK           0x1u
#define XTALK_WIDGET_ERR_CMD_COHERENT_INPLACE (XTALK_WIDGET_ERR_CMD_COHERENT_MASK << XTALK_WIDGET_ERR_CMD_COHERENT_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_DATA_SIZE_SHIFT         12
#define XTALK_WIDGET_ERR_CMD_DATA_SIZE_MASK          0x3u
#define XTALK_WIDGET_ERR_CMD_DATA_SIZE_INPLACE (XTALK_WIDGET_ERR_CMD_DATA_SIZE_MASK << XTALK_WIDGET_ERR_CMD_DATA_SIZE_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_BANDWIDTH_RESERVATION_SHIFT 11
#define XTALK_WIDGET_ERR_CMD_BANDWIDTH_RESERVATION_MASK 0x1u
#define XTALK_WIDGET_ERR_CMD_BANDWIDTH_RESERVATION_INPLACE (XTALK_WIDGET_ERR_CMD_BANDWIDTH_RESERVATION_MASK << XTALK_WIDGET_ERR_CMD_BANDWIDTH_RESERVATION_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_VALID_BYTE_PER_MESSAGE_SHIFT 10
#define XTALK_WIDGET_ERR_CMD_VALID_BYTE_PER_MESSAGE_MASK 0x1u
#define XTALK_WIDGET_ERR_CMD_VALID_BYTE_PER_MESSAGE_INPLACE (XTALK_WIDGET_ERR_CMD_VALID_BYTE_PER_MESSAGE_MASK << XTALK_WIDGET_ERR_CMD_VALID_BYTE_PER_MESSAGE_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_ERROR_SHIFT             9
#define XTALK_WIDGET_ERR_CMD_ERROR_MASK              0x1u
#define XTALK_WIDGET_ERR_CMD_ERROR_INPLACE (XTALK_WIDGET_ERR_CMD_ERROR_MASK << XTALK_WIDGET_ERR_CMD_ERROR_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ERR_CMD_BARRIER_SHIFT           8
#define XTALK_WIDGET_ERR_CMD_BARRIER_MASK            0x1u
#define XTALK_WIDGET_ERR_CMD_BARRIER_INPLACE (XTALK_WIDGET_ERR_CMD_BARRIER_MASK << XTALK_WIDGET_ERR_CMD_BARRIER_SHIFT)

/*
 * Widget identification word, the board's first word after the HQ revision word
 * at window offset 0x04. The field split
 * is the crosstalk widget layout in the IRIX kernel sources: revision in bits
 * 31:28, part number in bits 27:12,
 * manufacturer number in bits 11:1. The kernel and the standalone probe match
 * this widget by part 0xc003 and
 * manufacturer 0x2aa (the HQ4 constants of that source). The expected value in
 * the diagnostic's defaults table is
 * ID_EXPECT, which does not decompose to those two numbers under this layout;
 * see the device page.
 */
/* word WIDGET_ID: 32 bits */
/* software expectation */
#define XTALK_WIDGET_ID_WIDTH                        32
/* software expectation */
#define XTALK_WIDGET_ID_REVISION_SHIFT               28
#define XTALK_WIDGET_ID_REVISION_MASK                0xfu
#define XTALK_WIDGET_ID_REVISION_INPLACE (XTALK_WIDGET_ID_REVISION_MASK << XTALK_WIDGET_ID_REVISION_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ID_PART_SHIFT                   12
#define XTALK_WIDGET_ID_PART_MASK                    0xffffu
#define XTALK_WIDGET_ID_PART_INPLACE (XTALK_WIDGET_ID_PART_MASK << XTALK_WIDGET_ID_PART_SHIFT)
/* software expectation */
#define XTALK_WIDGET_ID_MANUFACTURER_SHIFT           1
#define XTALK_WIDGET_ID_MANUFACTURER_MASK            0x7ffu
#define XTALK_WIDGET_ID_MANUFACTURER_INPLACE (XTALK_WIDGET_ID_MANUFACTURER_MASK << XTALK_WIDGET_ID_MANUFACTURER_SHIFT)

/*
 * Interrupt destination, upper word, window offset 0x34 in the widget header's
 * layout (the kernel's stores for the HQ4
 * copy of the pair land at 0x30 and 0x38; see the host-interface page). Vector
 * in bits 31:24, target widget in bits
 * 19:16, address bits 47:32 in bits 15:0. That is the widget header's layout.
 * The HQ4's own destination
 * register in its own register space is a separate register and packs the
 * target widget in bits 27:24
 * (inferred, see the MGRAS page); no source shows that the words at 0x30 and
 * 0x38 follow either layout.
 */
/* word WIDGET_INTDEST_UPPER: 32 bits */
/* software expectation */
#define XTALK_WIDGET_INTDEST_UPPER_WIDTH             32
/* software expectation */
#define XTALK_WIDGET_INTDEST_UPPER_VECTOR_SHIFT      24
#define XTALK_WIDGET_INTDEST_UPPER_VECTOR_MASK       0xffu
#define XTALK_WIDGET_INTDEST_UPPER_VECTOR_INPLACE (XTALK_WIDGET_INTDEST_UPPER_VECTOR_MASK << XTALK_WIDGET_INTDEST_UPPER_VECTOR_SHIFT)
/* software expectation */
#define XTALK_WIDGET_INTDEST_UPPER_TARGET_WIDGET_SHIFT 16
#define XTALK_WIDGET_INTDEST_UPPER_TARGET_WIDGET_MASK 0xfu
#define XTALK_WIDGET_INTDEST_UPPER_TARGET_WIDGET_INPLACE (XTALK_WIDGET_INTDEST_UPPER_TARGET_WIDGET_MASK << XTALK_WIDGET_INTDEST_UPPER_TARGET_WIDGET_SHIFT)
/* software expectation */
#define XTALK_WIDGET_INTDEST_UPPER_ADDRESS_HIGH_SHIFT 0
#define XTALK_WIDGET_INTDEST_UPPER_ADDRESS_HIGH_MASK 0xffffu
#define XTALK_WIDGET_INTDEST_UPPER_ADDRESS_HIGH_INPLACE (XTALK_WIDGET_INTDEST_UPPER_ADDRESS_HIGH_MASK << XTALK_WIDGET_INTDEST_UPPER_ADDRESS_HIGH_SHIFT)

/*
 * Widget status word, window offset 0x0c. The crosstalk widget header in the
 * IRIX kernel sources puts the link-layer receive counter in bits
 * 31:24, the transmit counter in bits 23:16 and the pending-request count in
 * bits 4:0. The diagnostic expects 0 at
 * power-up.
 */
/* word WIDGET_STATUS: 32 bits */
/* software expectation */
#define XTALK_WIDGET_STATUS_WIDTH                    32
/* software expectation */
#define XTALK_WIDGET_STATUS_LLP_RECEIVE_COUNT_SHIFT  24
#define XTALK_WIDGET_STATUS_LLP_RECEIVE_COUNT_MASK   0xffu
#define XTALK_WIDGET_STATUS_LLP_RECEIVE_COUNT_INPLACE (XTALK_WIDGET_STATUS_LLP_RECEIVE_COUNT_MASK << XTALK_WIDGET_STATUS_LLP_RECEIVE_COUNT_SHIFT)
/* software expectation */
#define XTALK_WIDGET_STATUS_LLP_TRANSMIT_COUNT_SHIFT 16
#define XTALK_WIDGET_STATUS_LLP_TRANSMIT_COUNT_MASK  0xffu
#define XTALK_WIDGET_STATUS_LLP_TRANSMIT_COUNT_INPLACE (XTALK_WIDGET_STATUS_LLP_TRANSMIT_COUNT_MASK << XTALK_WIDGET_STATUS_LLP_TRANSMIT_COUNT_SHIFT)
/* software expectation */
#define XTALK_WIDGET_STATUS_PENDING_SHIFT            0
#define XTALK_WIDGET_STATUS_PENDING_MASK             0x1fu
#define XTALK_WIDGET_STATUS_PENDING_INPLACE (XTALK_WIDGET_STATUS_PENDING_MASK << XTALK_WIDGET_STATUS_PENDING_SHIFT)

/* software expectation */
#define XTALK_CONTROL_EXPECT                         0x32fu
/* software expectation */
#define XTALK_ERR_ADDR_HI_EXPECT                     0x0u
/* software expectation */
#define XTALK_ERR_ADDR_LO_EXPECT                     0x0u
/* software expectation */
#define XTALK_ERR_CMD_EXPECT                         0x0u
/* software expectation */
#define XTALK_ID_EXPECT                              0xe001d55u
/* software expectation */
#define XTALK_INTR_DEST_HI_EXPECT                    0x0u
/* software expectation */
#define XTALK_INTR_DEST_LO_EXPECT                    0x0u
/* software expectation */
#define XTALK_LLP_CONFIG_EXPECT                      0x3ff1810u
/* software expectation */
#define XTALK_REQ_TIMEOUT_EXPECT                     0xfffffu
/* software expectation */
#define XTALK_STATUS_EXPECT                          0x0u
/* software expectation */
#define XTALK_TARGET_FLUSH_EXPECT                    0x0u

#endif /* XTALK_GEN_H */
