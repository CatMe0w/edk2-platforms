/**
  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef __SPACEMIT_MM_LIB_H__
#define __SPACEMIT_MM_LIB_H__

/**
  Map controller register to GCD memory map io space.

  @param  Base                  Controller register base address.
  @param  Size                  Controller register size.

  @retval EFI_SUCCESS           Map controller register to GCD MMIO space successful.
  @retval EFI_NOT_AVAILABLE_YET The attributes cannot be set because CPU architectural protocol is
                                not available yet.
  @retval  Others          - As the error code indicates

**/
EFI_STATUS
EFIAPI
MapRegToGcdMmioSpace (
  IN UINT64  Base,
  IN UINT64  Size
  );

/**
  Map controller register to GCD runtime memory map io space.

  @param  Base                  Controller register base address.
  @param  Size                  Controller register size.

  @retval EFI_SUCCESS           Map controller register to GCD MMIO space successful.
  @retval EFI_NOT_AVAILABLE_YET The attributes cannot be set because CPU architectural protocol is
                                not available yet.
  @retval  Others          - As the error code indicates

**/
EFI_STATUS
EFIAPI
MapRegToGcdRunTimeMmioSpace (
  IN UINT64  Base,
  IN UINT64  Size
  );

#endif /* ifndef __SPACEMIT_MM_LIB_H__ */
