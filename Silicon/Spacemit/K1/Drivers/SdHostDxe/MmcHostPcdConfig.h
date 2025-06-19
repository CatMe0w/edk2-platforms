/** @file
  Sd/emmc controller resource configuration definitions.

  Copyright (c) 2025, Spacemit Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef _MMCHOST_PCD_CONFIG_H_
#define _MMCHOST_PCD_CONFIG_H_

typedef struct {
  UINT64     RegBase;
  UINT32     SourceClkMHz;
  UINT32     BusWidth;
  UINT32     DetectGpio;
  UINT32     PluginState;
  BOOLEAN    IsEmmc;
  BOOLEAN    PIOTransferMode;
  BOOLEAN    DisableMultiBlock;
} MMC_HOST_CONTROLLER_RESOURCE;

typedef struct {
  UINT16                          Num;
  MMC_HOST_CONTROLLER_RESOURCE    Controller[0];
} MMC_HOST_CONTROLLER_CONFIG_ARRAY;

#endif // _MMCHOST_PCD_CONFIG_H_
