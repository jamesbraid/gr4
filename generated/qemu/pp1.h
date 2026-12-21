/* generated from devices/pp1/registers.toml by defs-gen - do not edit, change
 * the source */
/* SPDX-License-Identifier: BSD-3-Clause */
/* defs-gen 5 */
/* input sha256 9edde1fa50ed6bd7f353e724bc43e65dfbf534dae15e1c29ab12314f0c42cb97 */
/* PP1 raster state registers of the Impact graphics */
/* Names are MGRAS_PP1_*; name source: ours. */
/* A register-indexed space has _INDEX numbers, not byte offsets. */
#ifndef HW_MGRAS_PP1_REGS_H
#define HW_MGRAS_PP1_REGS_H

#include "hw/core/registerfields.h"

#define MGRAS_PP1_PIXEL_COMMAND_INDEX 61792 /* inferred */

#define MGRAS_PP1_BLEND_FACTOR_INDEX 61797 /* inferred */

#define MGRAS_PP1_STENCIL_MODE_INDEX 61798 /* inferred */

#define MGRAS_PP1_STENCIL_MASK_INDEX 61799 /* inferred */

#define MGRAS_PP1_DEPTH_MODE_INDEX 61800 /* inferred */

#define MGRAS_PP1_ALPHA_TEST_MODE_INDEX 61801 /* inferred */

#define MGRAS_PP1_ACCUMULATION_MODE_INDEX 61802 /* inferred */

#define MGRAS_PP1_BLEND_COLOR_RG_INDEX 61803 /* inferred */

#define MGRAS_PP1_BLEND_COLOR_BA_INDEX 61804 /* inferred */

#define MGRAS_PP1_DRB_POINTERS_INDEX 61805 /* inferred */
FIELD(MGRAS_PP1_DRB_POINTERS, PAGE_B, 10, 10) /* software expectation */
FIELD(MGRAS_PP1_DRB_POINTERS, PAGE_A, 0, 10) /* software expectation */

#define MGRAS_PP1_DRB_SIZE_INDEX 61806 /* inferred */
FIELD(MGRAS_PP1_DRB_SIZE, AUTO_FLUSH_OFF, 10, 1) /* inferred */
FIELD(MGRAS_PP1_DRB_SIZE, DMA_LINE_COUNT_MASK, 8, 2) /* inferred */
/* software expectation */
FIELD(MGRAS_PP1_DRB_SIZE, RASTER_ENGINES_MINUS_1, 6, 2)
FIELD(MGRAS_PP1_DRB_SIZE, TILE_COLUMNS_36BIT, 2, 4) /* software expectation */
FIELD(MGRAS_PP1_DRB_SIZE, TILE_COLUMNS_9BIT, 0, 2) /* software expectation */

#define MGRAS_PP1_TAG_MODE_INDEX 61807 /* inferred */

#define MGRAS_PP1_TAG_DATA_RED_INDEX 61808 /* inferred */

#define MGRAS_PP1_TAG_DATA_GREEN_INDEX 61809 /* inferred */

#define MGRAS_PP1_TAG_DATA_BLUE_INDEX 61810 /* inferred */

#define MGRAS_PP1_TAG_DATA_ALPHA_INDEX 61811 /* inferred */

#define MGRAS_PP1_TAG_DATA_DEPTH_INDEX 61812 /* inferred */

#define MGRAS_PP1_PIXEL_COORDINATE_INDEX 61813 /* inferred */

#define MGRAS_PP1_PIXEL_COLOR_RED_INDEX 61814 /* inferred */

#define MGRAS_PP1_PIXEL_COLOR_GREEN_INDEX 61815 /* inferred */

#define MGRAS_PP1_PIXEL_COLOR_BLUE_INDEX 61816 /* inferred */

#define MGRAS_PP1_PIXEL_COLOR_ALPHA_INDEX 61817 /* inferred */

#define MGRAS_PP1_PIXEL_COLOR_ACCUMULATION_INDEX 61818 /* inferred */

#define MGRAS_PP1_WINDOW_MODE_INDEX 61819 /* inferred */

#define MGRAS_PP1_MAIN_BUFFER_SELECT_INDEX 61822 /* inferred */

#define MGRAS_PP1_OVERLAY_BUFFER_SELECT_INDEX 61823 /* inferred */

#define MGRAS_PP1_DRB_POINTERS_COMMAND_WORD 0x196d04u /* software expectation */
#define MGRAS_PP1_DRB_SIZE_COMMAND_WORD 0x196e04u /* software expectation */

#endif /* HW_MGRAS_PP1_REGS_H */
