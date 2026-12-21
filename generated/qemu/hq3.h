/* generated from devices/hq3/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 a78f91b4c444b7f1a491c4cfb69e6246c26e9212896e441db5fae3cd8a2e0cf2 */
/* host interface and command processor registers for the Impact graphics
 * subsystem */
/* Names are MGRAS_HQ3_*; name source: ours. */
/* A register-indexed space has _INDEX numbers, not byte offsets. */
#ifndef HW_MGRAS_HQ3_REGS_H
#define HW_MGRAS_HQ3_REGS_H

#include "hw/core/registerfields.h"

#define MGRAS_HQ3_PC_INDEX 6144 /* inferred */

#define MGRAS_HQ3_CP_DATA_INDEX 7168 /* inferred */

#define MGRAS_HQ3_RSS_DIAG_INDEX 12288 /* inferred */

#define MGRAS_HQ3_CONFIG_INDEX 16384 /* inferred */
FIELD(MGRAS_HQ3_CONFIG, DIAG_LOOPBACK, 7, 1) /* inferred */
FIELD(MGRAS_HQ3_CONFIG, DIAG_ROUTE, 4, 2) /* inferred */
#define MGRAS_HQ3_CONFIG_DIAG_ROUTE_GE0 2 /* inferred */
#define MGRAS_HQ3_CONFIG_DIAG_ROUTE_GE1 3 /* inferred */
FIELD(MGRAS_HQ3_CONFIG, UCODE_STALL, 3, 1) /* inferred */
FIELD(MGRAS_HQ3_CONFIG, BIG_ENDIAN, 2, 1) /* unknown */

#define MGRAS_HQ3_FLAG_CTX_INDEX 16385 /* inferred */

#define MGRAS_HQ3_FLAG_SET_PRIV_INDEX 16386 /* software expectation */

#define MGRAS_HQ3_FLAG_CLR_PRIV_INDEX 16387 /* inferred */

#define MGRAS_HQ3_FLAG_ENAB_SET_INDEX 16388 /* software expectation */

#define MGRAS_HQ3_FLAG_ENAB_CLR_INDEX 16389 /* inferred */

#define MGRAS_HQ3_INTR_ENAB_SET_INDEX 16390 /* software expectation */
FIELD(MGRAS_HQ3_INTR_ENAB_SET, DFIFO_BELOW_LOW, 31, 1) /* software expectation */
/* software expectation */
FIELD(MGRAS_HQ3_INTR_ENAB_SET, DFIFO_ABOVE_HIGH, 30, 1)
FIELD(MGRAS_HQ3_INTR_ENAB_SET, CFIFO_BELOW_LOW, 27, 1) /* software expectation */
/* software expectation */
FIELD(MGRAS_HQ3_INTR_ENAB_SET, CFIFO_ABOVE_HIGH, 26, 1)

#define MGRAS_HQ3_INTR_ENAB_CLR_INDEX 16391 /* inferred */

#define MGRAS_HQ3_CFIFO_HIWATER_INDEX 16392 /* inferred */

#define MGRAS_HQ3_CFIFO_LOWATER_INDEX 16393 /* inferred */

/* inferred; name source: public (OpenBSD impact(4) driver register header) */
#define MGRAS_HQ3_CFIFO_DELAY_INDEX 16394

#define MGRAS_HQ3_DFIFO_HIWATER_INDEX 16395 /* inferred */

#define MGRAS_HQ3_DFIFO_LOWATER_INDEX 16396 /* inferred */

/* inferred; name source: public (OpenBSD impact(4) driver register header) */
#define MGRAS_HQ3_DFIFO_DELAY_INDEX 16397

#define MGRAS_HQ3_GE0_DIAG_DATA_INDEX 16400 /* inferred */

#define MGRAS_HQ3_GE0_DIAG_INDEX_INDEX 16401 /* inferred */

#define MGRAS_HQ3_GE1_DIAG_DATA_INDEX 16402 /* inferred */

#define MGRAS_HQ3_GE1_DIAG_INDEX_INDEX 16403 /* inferred */

#define MGRAS_HQ3_CTX_SWITCH_INDEX 16404 /* inferred */

#define MGRAS_HQ3_CFIFO_PRIV_INDEX 16416 /* inferred */

#define MGRAS_HQ3_CTX_DATA_INDEX 16448 /* inferred */

#define MGRAS_HQ3_BFIFO_HIWATER_INDEX 16450 /* inferred */

#define MGRAS_HQ3_BFIFO_LOWATER_INDEX 16451 /* inferred */

#define MGRAS_HQ3_BFIFO_DELAY_INDEX 16452 /* inferred */

#define MGRAS_HQ3_GIO_CONFIG_INDEX 16453 /* inferred */
FIELD(MGRAS_HQ3_GIO_CONFIG, FIFO_HIGH_WATER, 12, 1) /* inferred */
FIELD(MGRAS_HQ3_GIO_CONFIG, BUS_BYPASS, 6, 1) /* inferred */
FIELD(MGRAS_HQ3_GIO_CONFIG, TLB_UPDATE, 3, 1) /* inferred */
FIELD(MGRAS_HQ3_GIO_CONFIG, EXT_PIPE_REGISTER, 2, 1) /* inferred */
FIELD(MGRAS_HQ3_GIO_CONFIG, DISPLAY_BUS_BIG_ENDIAN, 1, 1) /* unknown */
FIELD(MGRAS_HQ3_GIO_CONFIG, HOST_BIG_ENDIAN, 0, 1) /* unknown */

#define MGRAS_HQ3_REG_4080_INDEX 16512 /* inferred */
#define MGRAS_HQ3_REG_4080_COUNT 64
#define MGRAS_HQ3_REG_4080_STRIDE 1

#define MGRAS_HQ3_REG_40C0_INDEX 16576 /* inferred */
#define MGRAS_HQ3_REG_40C0_COUNT 128
#define MGRAS_HQ3_REG_40C0_STRIDE 1

#define MGRAS_HQ3_REG_4140_INDEX 16704 /* inferred */
#define MGRAS_HQ3_REG_4140_COUNT 64
#define MGRAS_HQ3_REG_4140_STRIDE 1

#define MGRAS_HQ3_GIO_CTX_INDEX 16768 /* inferred */
#define MGRAS_HQ3_GIO_CTX_COUNT 64
#define MGRAS_HQ3_GIO_CTX_STRIDE 1

#define MGRAS_HQ3_TLB_ENTRIES_INDEX 16896 /* inferred */
#define MGRAS_HQ3_TLB_ENTRIES_COUNT 32
#define MGRAS_HQ3_TLB_ENTRIES_STRIDE 1

#define MGRAS_HQ3_TLB_FAULT_PAGE_INDEX 16928 /* inferred */

#define MGRAS_HQ3_TLB_VALID_INDEX 16960 /* inferred */

#define MGRAS_HQ3_STATUS_INDEX 49152 /* inferred */
FIELD(MGRAS_HQ3_STATUS, INTERRUPT_PENDING, 15, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, DMA_BUSY, 12, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, HOST_IDLE, 10, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, RE_BUSY, 9, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, DFIFO_BELOW_LOW, 8, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, DFIFO_ABOVE_HIGH, 7, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, DFIFO_HALF, 6, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, DFIFO_FULL, 5, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, CFIFO_BELOW_LOW, 4, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, CFIFO_ABOVE_HIGH, 3, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, VBLANK, 2, 1) /* unknown */
FIELD(MGRAS_HQ3_STATUS, PIPE_IDLE, 1, 1) /* inferred */
FIELD(MGRAS_HQ3_STATUS, COMMANDS_DONE, 0, 1) /* inferred */

#define MGRAS_HQ3_FIFO_STATUS_INDEX 49153 /* inferred */
FIELD(MGRAS_HQ3_FIFO_STATUS, CFIFO_HIWATER_MARK, 22, 7) /* inferred */
FIELD(MGRAS_HQ3_FIFO_STATUS, DFIFO_DEPTH, 15, 7) /* inferred */
FIELD(MGRAS_HQ3_FIFO_STATUS, CFIFO_VALID, 7, 8) /* inferred */
FIELD(MGRAS_HQ3_FIFO_STATUS, CFIFO_DEPTH, 0, 7) /* inferred */

#define MGRAS_HQ3_FLAG_SET_INDEX 49154 /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, CONTEXT_SAVED, 19, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, GE_DIAG, 18, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, GE_DATA, 17, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, DONE, 16, 1) /* inferred */
/* software expectation */
FIELD(MGRAS_HQ3_FLAG_SET, DMA_ACCESS_OR_STACK_OVERFLOW, 15, 1)
/* software expectation */
FIELD(MGRAS_HQ3_FLAG_SET, CFIFO_PRIVILEGE_VIOLATION, 14, 1)
FIELD(MGRAS_HQ3_FLAG_SET, DMA_ADDRESS_ERROR, 13, 1) /* software expectation */
FIELD(MGRAS_HQ3_FLAG_SET, BUFFER_SWAP, 10, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, UCODE_ERROR, 9, 1) /* software expectation */
FIELD(MGRAS_HQ3_FLAG_SET, TLB_MISS, 7, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, CONTEXT_LOADED, 6, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, DMA_DONE, 4, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, DFIFO_LOWATER, 3, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, CFIFO_HIWATER, 2, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, CFIFO_LOWATER, 1, 1) /* inferred */
FIELD(MGRAS_HQ3_FLAG_SET, RETRACE, 0, 1) /* inferred */

#define MGRAS_HQ3_FLAG_CLR_INDEX 49155 /* inferred */

#define MGRAS_HQ3_REG_C004_INDEX 49156 /* inferred */

#define MGRAS_HQ3_REG_C005_INDEX 49157 /* inferred */

#define MGRAS_HQ3_CFIFO_USER_INDEX 49184 /* inferred */

#define MGRAS_HQ3_GIO_STATUS_INDEX 49216 /* inferred */
FIELD(MGRAS_HQ3_GIO_STATUS, DISPLAY_BUS_BUSY, 5, 1) /* inferred */
FIELD(MGRAS_HQ3_GIO_STATUS, BFIFO_DEPTH, 0, 5) /* inferred */

#define MGRAS_HQ3_DMA_BUSY_INDEX 49217 /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, ADDRESS_GEN_DMA, 12, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, RASTER_DMA, 11, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, MASTER_DMA, 9, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, RASTER_IF, 4, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, FIELD_3, 3, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, CFIFO, 2, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, HOST_IF, 1, 1) /* inferred */
FIELD(MGRAS_HQ3_DMA_BUSY, SYNC, 0, 1) /* inferred */

#define MGRAS_HQ3_CFIFO_GL_INDEX 53280 /* inferred */

#define MGRAS_HQ3_CFIFO_CTL_WIDTH 32 /* inferred; word */
FIELD(MGRAS_HQ3_CFIFO_CTL, PIXEL, 31, 1) /* software expectation */
FIELD(MGRAS_HQ3_CFIFO_CTL, PAD_FLAG, 30, 1) /* inferred */
FIELD(MGRAS_HQ3_CFIFO_CTL, CONVERT, 23, 7) /* software expectation */
FIELD(MGRAS_HQ3_CFIFO_CTL, KERNEL, 22, 1) /* software expectation */
FIELD(MGRAS_HQ3_CFIFO_CTL, SYNC, 21, 1) /* software expectation */
FIELD(MGRAS_HQ3_CFIFO_CTL, COMMAND, 8, 13) /* software expectation */
FIELD(MGRAS_HQ3_CFIFO_CTL, BYTES, 0, 8) /* software expectation */

#define MGRAS_HQ3_CFIFO_INLINE_WIDTH 32 /* inferred; word */
FIELD(MGRAS_HQ3_CFIFO_INLINE, INLINE, 31, 1) /* inferred */
FIELD(MGRAS_HQ3_CFIFO_INLINE, FIRST_OFFSET, 22, 2) /* inferred */
FIELD(MGRAS_HQ3_CFIFO_INLINE, LENGTH, 0, 20) /* inferred */

#define MGRAS_HQ3_CTX_FLAGS_WORD_WIDTH 32 /* unknown; word */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, FIRST_LOAD, 31, 1) /* inferred */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, NOTHING_SAVED, 30, 1) /* inferred */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, WINDOW_CHANGED, 29, 1) /* inferred */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, FIELD_28, 28, 1) /* unknown */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, XSERVER_SHADOW, 27, 1) /* software expectation */
FIELD(MGRAS_HQ3_CTX_FLAGS_WORD, BANKS_CHANGED, 26, 1) /* software expectation */

#define MGRAS_HQ3_BFIFO_DELAY_DEFAULT 0x64u /* software expectation */
#define MGRAS_HQ3_BFIFO_HIWATER_DEFAULT 0x8u /* software expectation */
#define MGRAS_HQ3_BFIFO_LOWATER_DEFAULT 0x2u /* software expectation */
#define MGRAS_HQ3_BFIFO_MAX 0x10u /* inferred */
#define MGRAS_HQ3_CFIFO_CLASS_DMA_BANK_HOST 0x8u /* inferred */
#define MGRAS_HQ3_CFIFO_CLASS_DMA_BANK_SECOND 0xau /* inferred */
#define MGRAS_HQ3_CFIFO_CLASS_SYNC 0xeu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_BITMAP 0x94u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CLEAN_UP_1D 0xb0u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CLEAN_UP_2D 0xb1u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CLEAR_COLOUR 0x15u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CLEAR_DEPTH 0x4au /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CLEAR_STENCIL 0x4cu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CONTEXT_CONFIG 0x8cu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_CONTEXT_OPEN 0x6u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_COPY_TILE 0x8eu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_DETAIL_TEXTURE_FUNC 0xecu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_DRAW_POINT_SIMPLE 0xe0u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_END_GENERIC 0xccu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_EVAL_COORD_1D 0xabu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_EVAL_COORD_2D 0xacu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_EVAL_MESH_1D 0xa9u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_EVAL_MESH_2D 0xaau /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_FAST_COPY_PIXELS 0x86u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_FILLER 0xe1u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_FLUSH 0x36u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GENERAL_BITMAP 0x91u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GET_PIXELS 0xdbu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_MEMORY_READ 0xfcu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_MEMORY_WRITE_ADDR 0xfbu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_MEMORY_WRITE_CHUNK 0xfdu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_MEMORY_WRITE_END 0xfau /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_STATE_BLOCK 0x80u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_GE_TABLE_LOAD 0x82u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_COLOR_INDEX_CONTEXT 0xau /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_COLOR_TABLE 0x89u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_CONVOLVE_2D_STATE 0x85u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_FAST_PATH 0x88u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_FORMAT_VALUES 0x9au /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_PIXEL_STATE_BLOCK 0xcdu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_INIT_RGB_CONTEXT 0x9u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_LOAD_RASTER_POS_INFO 0xd7u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_NORMAL_3F 0xdfu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_QUERY 0xa2u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RASTER_PAIRS 0x7fu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RASTER_TRIPLES 0x7cu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_READ_TEXTURE 0xf0u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RESET_HISTOGRAM_MEMORY 0x83u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RESTORE_RASTER_STATE 0xd3u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RESTORE_TEXTURE_MODE 0xeau /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RESULT_BEGIN 0x61u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RESULT_END 0x62u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_RETURN_HISTOGRAM_PIO 0x8bu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SAVE_RASTER_STATE 0xd2u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SAVE_TEXTURE_MODE 0xe9u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SCHEDULE_SWAP 0x37u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SCISSOR 0x39u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SCISSOR_TEST_ENABLE 0x6eu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECTION_NAME_POP 0xc6u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECTION_NAME_PUSH 0xc7u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECTION_NAME_REPLACE 0xc5u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECTION_NAME_STACK_INIT 0xc4u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECT_ENTER 0xcbu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SELECT_EXIT 0xc9u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SEND_HISTOGRAM_FILLS 0xd4u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SEND_MAP_DATA_1D 0xb2u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SEND_MAP_DATA_2D 0xb3u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SEND_MINMAX_FILLS 0xd5u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SEND_PIXELS 0x8du /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SPIN_AND_RETURN 0xa1u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_SWAP_TMESH 0xdcu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_TEXTURE_LOAD 0x9bu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_TEXTURE_LOAD_END 0x9cu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_TEXTURE_OFF 0xcu /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_UPDATE_RASTER_POS 0xd6u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_VALIDATE_BANKS 0x98u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_VIEWPORT 0x33u /* inferred */
#define MGRAS_HQ3_CFIFO_CMD_WINDOW_CLIP_PACKET 0xe4u /* inferred */
#define MGRAS_HQ3_CFIFO_DELAY_DEFAULT 0x64u /* software expectation */
#define MGRAS_HQ3_CFIFO_HIWATER_DEFAULT 0x28u /* software expectation */
#define MGRAS_HQ3_CFIFO_LOWATER_DEFAULT 0x14u /* software expectation */
#define MGRAS_HQ3_CTX_BANK_WORD_FIRST 0x10u /* software expectation */
#define MGRAS_HQ3_CTX_BANK_WORD_SECOND 0x11u /* software expectation */
#define MGRAS_HQ3_CTX_XSERVER_WORD_FIRST 0x12u /* inferred */
#define MGRAS_HQ3_CTX_XSERVER_WORD_LAST 0x27u /* inferred */
#define MGRAS_HQ3_DFIFO_DELAY_DEFAULT 0x64u /* software expectation */
#define MGRAS_HQ3_DFIFO_HIWATER_DEFAULT 0x28u /* software expectation */
#define MGRAS_HQ3_DFIFO_LOWATER_DEFAULT 0x14u /* software expectation */
#define MGRAS_HQ3_INIT_BFIFO_DELAY 0x8cu /* software expectation */
#define MGRAS_HQ3_INIT_BFIFO_HIWATER 0x6u /* software expectation */
#define MGRAS_HQ3_INIT_BFIFO_LOWATER 0x2u /* software expectation */
#define MGRAS_HQ3_INIT_CFIFO_DELAY 0x64u /* software expectation */
#define MGRAS_HQ3_INIT_CFIFO_HIWATER 0x20u /* software expectation */
#define MGRAS_HQ3_INIT_CFIFO_LOWATER 0x14u /* software expectation */
#define MGRAS_HQ3_INIT_CONFIG 0x7e8cu /* software expectation */
#define MGRAS_HQ3_INIT_DFIFO_DELAY 0xfffu /* software expectation */
#define MGRAS_HQ3_INIT_DFIFO_HIWATER 0x28u /* software expectation */
#define MGRAS_HQ3_INIT_DFIFO_LOWATER 0x14u /* software expectation */
#define MGRAS_HQ3_INIT_FLAG_ENABLE 0x11000fu /* software expectation */
#define MGRAS_HQ3_INIT_GIO_CONFIG 0x765b900fu /* software expectation */
#define MGRAS_HQ3_INIT_INTR_ENABLE 0x4400e200u /* software expectation */
#define MGRAS_HQ3_TLB_ENTRIES 0x20u /* software expectation */
#define MGRAS_HQ3_TLB_PAGE_SHIFT 0xcu /* software expectation */
#define MGRAS_HQ3_TOKEN_CLIENT_GE_DMA_SETUP 0x9du /* software expectation */
#define MGRAS_HQ3_TOKEN_CLIENT_POLYGON_STIPPLE_LOAD 0x4eu /* inferred */
#define MGRAS_HQ3_TOKEN_READBACK_BEGIN 0x96u /* software expectation */
#define MGRAS_HQ3_TOKEN_READBACK_END 0x97u /* software expectation */
#define MGRAS_HQ3_TOKEN_SECOND_TEXMODE 0x5fu /* software expectation */
#define MGRAS_HQ3_TOKEN_START_GE_COUNT 0xffu /* software expectation */
#define MGRAS_HQ3_TOKEN_TEX_BASE_WRITE 0xebu /* software expectation */
#define MGRAS_HQ3_TOKEN_TEX_READ_SETUP 0xe5u /* software expectation */
#define MGRAS_HQ3_TOKEN_TEX_RESTORE_PREP 0xe3u /* software expectation */
#define MGRAS_HQ3_TOKEN_TEX_WRITE_SETUP 0xd8u /* software expectation */
#define MGRAS_HQ3_TOKEN_TRANSFER_DONE 0xdau /* software expectation */
#define MGRAS_HQ3_UCODE_CONFIG_DEFAULT_GIO 0x7e8cu /* software expectation */
#define MGRAS_HQ3_UCODE_CONFIG_DEFAULT_XIO 0x108cu /* software expectation */
#define MGRAS_HQ3_UCODE_DISPATCH_SLOT_WORDS 0x2u /* inferred */
/* software expectation */
#define MGRAS_HQ3_UCODE_FORCE_STATUS_SET_GIO 0x62000000u
/* software expectation */
#define MGRAS_HQ3_UCODE_FORCE_STATUS_SET_XIO 0xea000000u
#define MGRAS_HQ3_UCODE_IMAGE_WORDS 0x1400u /* software expectation */
/* software expectation */
#define MGRAS_HQ3_UCODE_LISTING_CONTEXT_BASE_OFFSET 0x380u
/* software expectation */
#define MGRAS_HQ3_UCODE_LISTING_CONTEXT_SIZE_OFFSET 0x384u
#define MGRAS_HQ3_UCODE_LISTING_READ_BYTES 0x82cu /* software expectation */
#define MGRAS_HQ3_UCODE_RAM_OFFSET_GIO 0x40000u /* software expectation */
#define MGRAS_HQ3_UCODE_RAM_OFFSET_XIO 0x50000u /* software expectation */
#define MGRAS_HQ3_UCODE_RAM_WORDS 0x1800u /* inferred */
#define MGRAS_HQ3_UCODE_VERIFY_FLAG_WAIT 0x40000u /* software expectation */
#define MGRAS_HQ3_UCODE_WORD_MASK 0xffffffu /* software expectation */

#endif /* HW_MGRAS_HQ3_REGS_H */
