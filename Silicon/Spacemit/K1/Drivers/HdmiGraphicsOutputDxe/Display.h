// SPDX-License-Identifier: GPL-2.0

/*
 * Copyright (C) 2024 Spacemit Co., Ltd.
 *
 */

#ifndef _K1_DISPLAY_H_
#define _K1_DISPLAY_H_

#define HDMI_REG_BASE           (FixedPcdGet64(PcdSpacemitHDMIRegBase))
#define HDMI_DPU_REG_BASE       (FixedPcdGet64(PcdSpacemitHDMIDpuRegBase))
#define K1_APMU_BASE            (FixedPcdGet64(PcdSpacemitAPMURegBase))
#define K1_APB_SPARE_BASE       (FixedPcdGet64(PcdSpacemitAPBSpareRegBase))

#define OUTFMT_RGB121212  0
#define OUTFMT_RGB101010  1
#define OUTFMT_RGB888     2
#define OUTFMT_RGB666     12
#define OUTFMT_RGB565     13

#define DPU_INT_REG_24    0x960
#define DPU_INT_REG_14    0x938
#define HDMI_STATUS       0xc8

#define VIDEO_BPP32_BITS_PER_PIXEL   (32)
#define VIDEO_BPP32_BYTES_PER_PIXEL  (VIDEO_BPP32_BITS_PER_PIXEL / 8)

enum BIT_DEPTH {
  EIGHT_BPP  = 0,
  TEN_BPP    = 1,
  TWELVE_BPP = 2,
};

enum DPU_MODES {
  DPU_MODE_EDP = 0,
  DPU_MODE_MIPI,
  DPU_MODE_HDMI,
  DPU_MODE_LVDS,
  DPU_MODE_DP,
};

typedef struct  {
  const char *Name;
  UINT32   Refresh;
  UINT32   Xres;
  UINT32   Yres;
  UINT32   RealXres;
  UINT32   RealYres;
  UINT32   LeftMargin;
  UINT32   RightMargin;
  UINT32   UpperMargin;
  UINT32   LowerMargin;
  UINT32   HsyncLen;
  UINT32   VsyncLen;
  UINT32   HsyncInvert;
  UINT32   VsyncInvert;
  UINT32   InvertPixClock;
  UINT32   PixClockFreq;
  INT32    PixFmtOut;
  UINT32   Height; /* screen height in mm */
  UINT32   Width;  /* screen width in mm */
} _DISPLAY_MODEINFO;

typedef struct {
  UINT32 Width;
  UINT32 Height;
} GOP_MODE_DATA;
#endif
