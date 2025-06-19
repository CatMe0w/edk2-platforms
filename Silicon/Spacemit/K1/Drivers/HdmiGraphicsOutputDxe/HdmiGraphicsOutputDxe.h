/** @file

 Copyright (c) 2024, Spacemit Ltd. All rights reserved.<BR>
 Copyright (c) 2011, ARM Ltd. All rights reserved.<BR>
 SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef __HDMI_GRAPHICS__
#define __HDMI_GRAPHICS__

#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>

#include <Protocol/DevicePathToText.h>
#include <Protocol/EmbeddedExternalDevice.h>
#include <Protocol/GraphicsOutput.h>

typedef struct {
  VENDOR_DEVICE_PATH          Guid;
  EFI_DEVICE_PATH_PROTOCOL    End;
} HDMI_GRAPHICS_DEVICE_PATH;

typedef struct {
  UINTN                                   Signature;
  EFI_HANDLE                              Handle;
  EFI_GRAPHICS_OUTPUT_MODE_INFORMATION    ModeInfo;
  EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE       Mode;
  EFI_GRAPHICS_OUTPUT_PROTOCOL            Gop;
  HDMI_GRAPHICS_DEVICE_PATH               DevicePath;
  //  EFI_EVENT                             ExitBootServicesEvent;
} HDMI_INSTANCE;

#define HDMI_INSTANCE_SIGNATURE  SIGNATURE_32('h', 'd', 'm', 'i')
#define HMDI_INSTANCE_FROM_GOP_THIS(a)  CR(a, HDMI_INSTANCE, Gop, HDMI_INSTANCE_SIGNATURE)

EFI_STATUS
EFIAPI
GopQueryMode (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL           *This,
  IN UINT32                                 ModeNumber,
  OUT UINTN                                 *SizeOfInfo,
  OUT EFI_GRAPHICS_OUTPUT_MODE_INFORMATION  **Info
  );

EFI_STATUS
EFIAPI
GopSetMode (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL  *This,
  IN UINT32                        ModeNumber
  );

EFI_STATUS
EFIAPI
GopBlt (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL                *This,
  IN OUT EFI_GRAPHICS_OUTPUT_BLT_PIXEL           *BltBuffer,
  OPTIONAL IN EFI_GRAPHICS_OUTPUT_BLT_OPERATION  BltOperation,
  IN UINTN                                       SourceX,
  IN UINTN                                       SourceY,
  IN UINTN                                       DestinationX,
  IN UINTN                                       DestinationY,
  IN UINTN                                       Width,
  IN UINTN                                       Height,
  IN UINTN                                       Delta OPTIONAL // Number of BYTES in a row of the BltBuffer
  );

EFI_STATUS
HwInitializeDisplay (
  EFI_PHYSICAL_ADDRESS  *FbBase,
  UINTN                 *FbSize
  );

VOID
VideoSyncAll (
  UINTN  FbAddress,
  UINTN  FbSize
  );

#endif
