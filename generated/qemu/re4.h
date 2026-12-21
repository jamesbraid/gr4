/* generated from devices/re4/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 c649b8a1f0e5d3fc8d407b4202f5874fe4cdc54469809e5be91c3231e4df7af3 */
/* raster engine register contract for the Impact graphics */
/* Names are MGRAS_RE4_*; name source: ours. */
/* A register-indexed space has _INDEX numbers, not byte offsets. */
#ifndef HW_MGRAS_RE4_REGS_H
#define HW_MGRAS_RE4_REGS_H

#include "hw/core/registerfields.h"

#define MGRAS_RE4_TRI_X_MAJOR_INDEX 57344 /* inferred */

#define MGRAS_RE4_TRI_X_UPPER_INDEX 57345 /* inferred */

#define MGRAS_RE4_TRI_X_LOWER_INDEX 57346 /* inferred */

#define MGRAS_RE4_TRI_Y_TOP_INDEX 57347 /* inferred */

#define MGRAS_RE4_TRI_Y_MID_INDEX 57348 /* inferred */

#define MGRAS_RE4_TRI_Y_BOTTOM_INDEX 57349 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_MAJOR_HI_INDEX 57350 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_MAJOR_LO_INDEX 57351 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_UPPER_HI_INDEX 57352 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_UPPER_LO_INDEX 57353 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_LOWER_HI_INDEX 57354 /* inferred */

#define MGRAS_RE4_TRI_SLOPE_LOWER_LO_INDEX 57355 /* inferred */

#define MGRAS_RE4_AALINE_X_START_INDEX 57356 /* inferred */

#define MGRAS_RE4_AALINE_Y_START_INDEX 57357 /* inferred */

#define MGRAS_RE4_AALINE_X_END_INDEX 57358 /* inferred */

#define MGRAS_RE4_AALINE_Y_END_INDEX 57359 /* inferred */

#define MGRAS_RE4_AALINE_DX_INDEX 57360 /* inferred */

#define MGRAS_RE4_AALINE_DY_INDEX 57361 /* inferred */

#define MGRAS_RE4_AALINE_ADJUST_INDEX 57362 /* inferred */

#define MGRAS_RE4_INSTR_INDEX 57363 /* software expectation */
FIELD(MGRAS_RE4_INSTR, SETUP, 4, 1) /* software expectation */
FIELD(MGRAS_RE4_INSTR, OPCODE, 0, 4) /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_AREA_LEFT_TO_RIGHT 0 /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_AREA_RIGHT_TO_LEFT 1 /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_AALINE 2 /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_POINT 4 /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_LINE 5 /* software expectation */
#define MGRAS_RE4_INSTR_OPCODE_BLOCK 8 /* software expectation */

#define MGRAS_RE4_LINE_XY_START_INDEX 57408 /* inferred */

#define MGRAS_RE4_LINE_XY_END_INDEX 57409 /* inferred */

#define MGRAS_RE4_LINE_STEP_A_INDEX 57410 /* inferred */

#define MGRAS_RE4_LINE_STEP_B_INDEX 57411 /* inferred */

#define MGRAS_RE4_LINE_ERROR_OCTANT_INDEX 57412 /* inferred */

#define MGRAS_RE4_INSTR_ALIAS_INDEX 57413 /* software expectation */

#define MGRAS_RE4_BLOCK_XY_START_INDEX 57414 /* inferred */
FIELD(MGRAS_RE4_BLOCK_XY_START, X, 16, 16) /* inferred */
FIELD(MGRAS_RE4_BLOCK_XY_START, Y, 0, 16) /* inferred */

#define MGRAS_RE4_BLOCK_XY_END_INDEX 57415 /* inferred */
FIELD(MGRAS_RE4_BLOCK_XY_END, X, 16, 16) /* inferred */
FIELD(MGRAS_RE4_BLOCK_XY_END, Y, 0, 16) /* inferred */

#define MGRAS_RE4_BLOCK_XY_MOVE_INDEX 57416 /* inferred */

#define MGRAS_RE4_BLOCK_SAVED_OCTANT_INDEX 57417 /* inferred */

#define MGRAS_RE4_COLOR_PACKED_INDEX 57435 /* inferred */
FIELD(MGRAS_RE4_COLOR_PACKED, BLUE, 16, 8) /* inferred */
FIELD(MGRAS_RE4_COLOR_PACKED, GREEN, 8, 8) /* inferred */
FIELD(MGRAS_RE4_COLOR_PACKED, RED, 0, 8) /* inferred */

#define MGRAS_RE4_COLOR_RED_INDEX 57436 /* inferred */

#define MGRAS_RE4_COLOR_GREEN_INDEX 57437 /* inferred */

#define MGRAS_RE4_COLOR_BLUE_INDEX 57438 /* inferred */

#define MGRAS_RE4_COLOR_ALPHA_INDEX 57439 /* inferred */

#define MGRAS_RE4_COLOR_RED_EDGE_INDEX 57440 /* inferred */

#define MGRAS_RE4_COLOR_RED_SPAN_INDEX 57441 /* inferred */

#define MGRAS_RE4_COLOR_GREEN_EDGE_INDEX 57442 /* inferred */

#define MGRAS_RE4_COLOR_GREEN_SPAN_INDEX 57443 /* inferred */

#define MGRAS_RE4_COLOR_BLUE_EDGE_INDEX 57444 /* inferred */

#define MGRAS_RE4_COLOR_BLUE_SPAN_INDEX 57445 /* inferred */

#define MGRAS_RE4_COLOR_ALPHA_EDGE_INDEX 57446 /* inferred */

#define MGRAS_RE4_COLOR_ALPHA_SPAN_INDEX 57447 /* inferred */

#define MGRAS_RE4_DEPTH_HI_INDEX 57448 /* inferred */

#define MGRAS_RE4_DEPTH_LO_INDEX 57449 /* inferred */

#define MGRAS_RE4_DEPTH_SPAN_HI_INDEX 57450 /* inferred */

#define MGRAS_RE4_DEPTH_SPAN_LO_INDEX 57451 /* inferred */

#define MGRAS_RE4_DEPTH_EDGE_HI_INDEX 57452 /* inferred */

#define MGRAS_RE4_DEPTH_EDGE_LO_INDEX 57453 /* inferred */

#define MGRAS_RE4_GLYPH_HI_INDEX 57456 /* inferred */

#define MGRAS_RE4_GLYPH_LO_INDEX 57457 /* inferred */

#define MGRAS_RE4_XFER_ABORT_INDEX 57600 /* inferred */

#define MGRAS_RE4_XFER_CONTROL_INDEX 57602 /* inferred */
FIELD(MGRAS_RE4_XFER_CONTROL, BUSY, 4, 1) /* software expectation */
FIELD(MGRAS_RE4_XFER_CONTROL, READ, 3, 1) /* software expectation */
FIELD(MGRAS_RE4_XFER_CONTROL, DEVICE, 2, 1) /* software expectation */
#define MGRAS_RE4_XFER_CONTROL_DEVICE_FRAMEBUFFER 0 /* software expectation */
#define MGRAS_RE4_XFER_CONTROL_DEVICE_TEXTURE_MEMORY 1 /* software expectation */
FIELD(MGRAS_RE4_XFER_CONTROL, PIO_START, 1, 1) /* software expectation */
FIELD(MGRAS_RE4_XFER_CONTROL, DMA_START, 0, 1) /* software expectation */

#define MGRAS_RE4_FILL_MODE_INDEX 57616 /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, BLOCK_TYPE, 22, 3) /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_GLYPH_DATA 0 /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_STIPPLED_BLOCK 1 /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_PIO_READ 2 /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_PIO_WRITE 3 /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_DMA_READ 4 /* inferred */
#define MGRAS_RE4_FILL_MODE_BLOCK_TYPE_DMA_WRITE 5 /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, FAST_FILL, 20, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, SKIP_LAST_PIXEL, 10, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, LINE_ADVANCE, 7, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, LINE_OPAQUE, 6, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, LINE_STIPPLE, 5, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, GLYPH_OPAQUE, 4, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, GLYPH_STIPPLE, 3, 1) /* inferred */
FIELD(MGRAS_RE4_FILL_MODE, POLY_STIPPLE, 0, 1) /* inferred */

#define MGRAS_RE4_TEXTURE_MODE_FIRST_INDEX 57617 /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, DEPTH_TERM, 16, 3) /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, COLOUR_TABLE, 12, 4) /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_COLOUR_TABLE_NONE 0 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_COLOUR_TABLE_ALPHA 1 /* inferred */
/* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_COLOUR_TABLE_INTENSITY_OR_LUMINANCE_ALPHA 9
#define MGRAS_RE4_TEXTURE_MODE_FIRST_COLOUR_TABLE_RGB_LOOKUP 14 /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, TEXEL_CLASS, 9, 3) /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_TEXEL_CLASS_ALPHA 1 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_TEXEL_CLASS_LUMINANCE 2 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_TEXEL_CLASS_INTENSITY 3 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_TEXEL_CLASS_COLOUR 4 /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, TEXTURE_RAM_SELECT, 7, 2) /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, TEXTURE_RAM_SIZE_CODE, 5, 2) /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, LAYOUT, 3, 2) /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_LAYOUT_ONE_COMPONENT 0 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_LAYOUT_TWO_COMPONENT 1 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_LAYOUT_RGB 2 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_LAYOUT_RGBA 3 /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, ENVIRONMENT, 1, 2) /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_ENVIRONMENT_MODULATE 0 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_ENVIRONMENT_DECAL 1 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_ENVIRONMENT_BLEND 2 /* inferred */
#define MGRAS_RE4_TEXTURE_MODE_FIRST_ENVIRONMENT_ALPHA_ONLY 3 /* inferred */
FIELD(MGRAS_RE4_TEXTURE_MODE_FIRST, TEXTURE_ENABLE, 0, 1) /* inferred */

#define MGRAS_RE4_CONFIG_INDEX 57618 /* inferred */
FIELD(MGRAS_RE4_CONFIG, LINE_ROUND, 4, 1) /* inferred */
FIELD(MGRAS_RE4_CONFIG, Y_FLIP, 3, 1) /* inferred */
FIELD(MGRAS_RE4_CONFIG, TARGET_RASTER, 0, 1) /* inferred */

#define MGRAS_RE4_SCISSOR_X_INDEX 57619 /* inferred */

#define MGRAS_RE4_SCISSOR_Y_INDEX 57620 /* inferred */

#define MGRAS_RE4_WINDOW_ORIGIN_INDEX 57621 /* inferred */
FIELD(MGRAS_RE4_WINDOW_ORIGIN, Y, 16, 16) /* inferred */
FIELD(MGRAS_RE4_WINDOW_ORIGIN, X, 0, 16) /* inferred */

#define MGRAS_RE4_BACKGROUND_RG_INDEX 57664 /* inferred */

#define MGRAS_RE4_BACKGROUND_BA_INDEX 57665 /* inferred */

#define MGRAS_RE4_TEXENV_RG_INDEX 57666 /* inferred */

#define MGRAS_RE4_TEXENV_B_INDEX 57667 /* inferred */

#define MGRAS_RE4_FOG_RG_INDEX 57668 /* inferred */

#define MGRAS_RE4_FOG_B_INDEX 57669 /* inferred */

#define MGRAS_RE4_AALINE_CONFIG_INDEX 57670 /* inferred */
FIELD(MGRAS_RE4_AALINE_CONFIG, WIDTH, 1, 7) /* inferred */
FIELD(MGRAS_RE4_AALINE_CONFIG, SMOOTH, 0, 1) /* inferred */

#define MGRAS_RE4_SCREEN_MASK1_X_INDEX 57671 /* inferred */

#define MGRAS_RE4_SCREEN_MASK1_Y_INDEX 57672 /* inferred */

#define MGRAS_RE4_SCREEN_MASK2_X_INDEX 57673 /* inferred */

#define MGRAS_RE4_SCREEN_MASK2_Y_INDEX 57674 /* inferred */

#define MGRAS_RE4_SCREEN_MASK3_X_INDEX 57675 /* inferred */

#define MGRAS_RE4_SCREEN_MASK3_Y_INDEX 57676 /* inferred */

#define MGRAS_RE4_SCREEN_MASK4_X_INDEX 57677 /* inferred */

#define MGRAS_RE4_SCREEN_MASK4_Y_INDEX 57678 /* inferred */

#define MGRAS_RE4_WINDOW_MODE_INDEX 57679 /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, INSIDE4, 7, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, INSIDE3, 6, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, INSIDE2, 5, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, INSIDE1, 4, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, ENABLE4, 3, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, ENABLE3, 2, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, ENABLE2, 1, 1) /* inferred */
FIELD(MGRAS_RE4_WINDOW_MODE, ENABLE1, 0, 1) /* inferred */

#define MGRAS_RE4_XFER_SIZE_INDEX 57683 /* inferred */
FIELD(MGRAS_RE4_XFER_SIZE, LINES, 16, 16) /* inferred */
FIELD(MGRAS_RE4_XFER_SIZE, WIDTH, 0, 16) /* inferred */

#define MGRAS_RE4_XFER_ZOOM_INIT_INDEX 57684 /* inferred */

#define MGRAS_RE4_XFER_ZOOM_STEP_INDEX 57685 /* inferred */

#define MGRAS_RE4_XFER_MASK_LO_INDEX 57686 /* inferred */

#define MGRAS_RE4_XFER_MASK_HI_INDEX 57687 /* inferred */

#define MGRAS_RE4_XFER_COUNTERS_INDEX 57688 /* inferred */

#define MGRAS_RE4_XFER_MODE_INDEX 57689 /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, OPAQUE, 23, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, RGB_ORDER, 22, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, DECIMATE, 20, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, ZOOM, 19, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, READ_MASK_ENABLE, 18, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, UNPACK_LSB_FIRST, 17, 1) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, STRIDE_SKIP_BYTES, 14, 3) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, BEGIN_SKIP_BITS, 11, 3) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, BEGIN_SKIP_BYTES, 8, 3) /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, FORMAT, 4, 4) /* inferred */
#define MGRAS_RE4_XFER_MODE_FORMAT_COLOR_INDEX 0 /* inferred */
#define MGRAS_RE4_XFER_MODE_FORMAT_STENCIL 1 /* inferred */
#define MGRAS_RE4_XFER_MODE_FORMAT_DEPTH 2 /* inferred */
#define MGRAS_RE4_XFER_MODE_FORMAT_RGB 7 /* inferred */
#define MGRAS_RE4_XFER_MODE_FORMAT_RGBA 8 /* inferred */
FIELD(MGRAS_RE4_XFER_MODE, COMP_TYPE, 0, 4) /* inferred */

#define MGRAS_RE4_LINE_STIPPLE_PATTERN_INDEX 57690 /* inferred */

#define MGRAS_RE4_LINE_STIPPLE_REPEAT_INDEX 57691 /* inferred */

#define MGRAS_RE4_DEVICE_ADDR_INDEX 57692 /* inferred */

#define MGRAS_RE4_DEVICE_DATA_INDEX 57693 /* inferred */

#define MGRAS_RE4_STATUS_INDEX 57694 /* inferred */
FIELD(MGRAS_RE4_STATUS, PIXEL_BUSY, 10, 1) /* inferred */
FIELD(MGRAS_RE4_STATUS, RASTER_BUSY, 9, 1) /* inferred */
FIELD(MGRAS_RE4_STATUS, FIFO_EMPTY, 8, 1) /* inferred */
FIELD(MGRAS_RE4_STATUS, REVISION, 4, 4) /* inferred */
FIELD(MGRAS_RE4_STATUS, BOARD_INDEX, 2, 2) /* inferred */
FIELD(MGRAS_RE4_STATUS, CHIP_COUNT, 0, 2) /* inferred */

#define MGRAS_RE4_TOGGLE_CONTEXT_INDEX 57695 /* inferred */

/* inferred; name source: public (OpenBSD impact(4) driver register header) */
#define MGRAS_RE4_PP1_FILL_MODE_INDEX 57697

#define MGRAS_RE4_XFER_ZOOM_UNITY 0x100u /* software expectation */

#endif /* HW_MGRAS_RE4_REGS_H */
