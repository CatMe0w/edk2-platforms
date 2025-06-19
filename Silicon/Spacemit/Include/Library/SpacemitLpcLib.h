/** @file
  LPC Master Controller head file.

  @copyright
  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef __SPACEMIT_LPC_LIB_H__
#define __SPACEMIT_LPC_LIB_H__

UINT8
EFIAPI
LpcIoRead8 (
  IN UINTN Addr
  );

UINT8
EFIAPI
LpcMmioRead8(
  IN UINTN Addr
  );

VOID
EFIAPI
LpcMmioWrite8 (
  IN UINTN Addr,
  IN UINT8  Data
  );

VOID
EFIAPI
LpcIoWrite8 (
  IN UINTN Addr,
  IN UINT8  Data
  );

#endif     //__SPACEMIT_LPC_LIB_H__
