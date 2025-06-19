/** @file
 *
 *  Copyright (c) 2025, Spacemit Ltd. All rights reserved.
 *  Copyright (c) 2020, ARM Limited. All rights reserved.
 *  Copyright (c) 2017-2018, Andrei Warkentin <andrey.warkentin@gmail.com>
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include "HdmiGraphicsOutputDxe.h"
#include "Display.h"

#include <Library/BaseMemoryLib.h>

#define POS_TO_FB(posX, posY)  ((UINT8*)                                       \
                               ((UINTN)This->Mode->FrameBufferBase +           \
                                (posY) * This->Mode->Info->PixelsPerScanLine * \
                                VIDEO_BPP32_BYTES_PER_PIXEL +                  \
                                (posX) * VIDEO_BPP32_BYTES_PER_PIXEL))

BOOLEAN  mDisplayInitialized = FALSE;

GOP_MODE_DATA  mGopMode[] = {
  { 1920, 1080 }, /* 1080p */
};

const HDMI_INSTANCE  mHdmiTemplate = {
  HDMI_INSTANCE_SIGNATURE,
  NULL,                              // Handle
  {
    // ModeInfo
    0,                                     // Version
    1920,                                  // HorizontalResolution
    1080,                                  // VerticalResolution
    PixelBlueGreenRedReserved8BitPerColor, // PixelFormat
    {
      0, // RedMask;
      0, // GreenMask;
      0, // BlueMask;
      0  // ReservedMask
    },                               // PixelInformation
    1920,                            // PixelsPerScanLine
  },
  {
    // Mode
    ARRAY_SIZE (mGopMode),         // MaxMode;
    0,                             // Mode;
    NULL,                          // Info;
    0,                             // SizeOfInfo;
    0,                             // FrameBufferBase;
    0                              // FrameBufferSize;
  },
  {
    // Gop
    GopQueryMode,            // QueryMode
    GopSetMode,              // SetMode
    GopBlt,                  // Blt
    NULL                     // *Mode
  },
  {
    // DevicePath
    {
      {
        HARDWARE_DEVICE_PATH,        HW_VENDOR_DP,
        { (UINT8)(sizeof (VENDOR_DEVICE_PATH)),(UINT8)((sizeof (VENDOR_DEVICE_PATH)) >> 8) },
      },
      // Hardware Device Path for Hdmi
      EFI_CALLER_ID_GUID // Use the driver's GUID
    },
    {
      END_DEVICE_PATH_TYPE,
      END_ENTIRE_DEVICE_PATH_SUBTYPE,
      { sizeof (EFI_DEVICE_PATH_PROTOCOL),0 }
    }
  }
};

EFI_STATUS
InitializeDisplay (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL  *This
  )
{
  EFI_STATUS            Status;
  UINTN                 FbSize;
  EFI_PHYSICAL_ADDRESS  FbAddress;

  Status = HwInitializeDisplay (&FbAddress, &FbSize);
  if (!EFI_ERROR (Status)) {
    mDisplayInitialized = TRUE;
  }

  This->Mode->FrameBufferBase = FbAddress;
  This->Mode->FrameBufferSize = FbSize;

  return Status;
}

STATIC
VOID
ClearScreen (
  IN  EFI_GRAPHICS_OUTPUT_PROTOCOL  *This
  )
{
  EFI_GRAPHICS_OUTPUT_BLT_PIXEL  Fill;

  Fill.Red   = 0x00;
  Fill.Green = 0x00;
  Fill.Blue  = 0x00;
  This->Blt (
             This,
             &Fill,
             EfiBltVideoFill,
             0,
             0,
             0,
             0,
             This->Mode->Info->HorizontalResolution,
             This->Mode->Info->VerticalResolution,
             This->Mode->Info->HorizontalResolution *
             sizeof (EFI_GRAPHICS_OUTPUT_BLT_PIXEL)
             );
}

EFI_STATUS EFIAPI
GopQueryMode (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL           *This,
  IN UINT32                                 ModeNumber,
  OUT UINTN                                 *SizeOfInfo,
  OUT EFI_GRAPHICS_OUTPUT_MODE_INFORMATION  **ModeInfo
  )
{
  EFI_STATUS     Status;
  GOP_MODE_DATA  *Mode;

  if ((ModeInfo == NULL) || (SizeOfInfo == NULL) || (ModeNumber >= This->Mode->MaxMode)) {
    return EFI_INVALID_PARAMETER;
  }

  Status = gBS->AllocatePool (
                              EfiBootServicesData,
                              sizeof (EFI_GRAPHICS_OUTPUT_MODE_INFORMATION),
                              (VOID **)ModeInfo
                              );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  Mode = &mGopMode[ModeNumber];

  *SizeOfInfo = sizeof (EFI_GRAPHICS_OUTPUT_MODE_INFORMATION);
  CopyMem (*ModeInfo, This->Mode->Info, *SizeOfInfo);
  (*ModeInfo)->HorizontalResolution = Mode->Width;
  (*ModeInfo)->VerticalResolution   = Mode->Height;
  (*ModeInfo)->PixelsPerScanLine    = Mode->Width;

  return EFI_SUCCESS;
}

/**
 * GopSetMode() - set graphical output mode
 *
 * This function implements the SetMode() service.
 *
 * See the Unified Extensible Firmware Interface (UEFI) specification for
 * details.
 *
 * @This:               the graphical output protocol
 * @ModeNumber:        the mode to be set
 * Return:              status code
 */
EFI_STATUS EFIAPI
GopSetMode (
  IN EFI_GRAPHICS_OUTPUT_PROTOCOL  *This,
  IN UINT32                        ModeNumber
  )
{
  GOP_MODE_DATA  *Mode;

  if (ModeNumber >= This->Mode->MaxMode) {
    return EFI_UNSUPPORTED;
  }

  if (!mDisplayInitialized) {
    InitializeDisplay (This);
  }

  Mode = &mGopMode[ModeNumber];
  DEBUG (
         (DEBUG_INFO, "Setting mode %u from %u: %u x %u\n",
          ModeNumber, This->Mode->Mode, Mode->Width, Mode->Height)
         );

  This->Mode->Mode                       = ModeNumber;
  This->Mode->Info->Version              = 0;
  This->Mode->Info->HorizontalResolution = Mode->Width;
  This->Mode->Info->VerticalResolution   = Mode->Height;

  /*
   * NOTE: Windows REQUIRES BGR in 32 or 24 bit format.
   */
  This->Mode->Info->PixelFormat       = PixelBlueGreenRedReserved8BitPerColor;
  This->Mode->Info->PixelsPerScanLine = Mode->Width;
  This->Mode->SizeOfInfo              = sizeof (*This->Mode->Info);
  This->Mode->FrameBufferSize         = Mode->Width * Mode->Height * VIDEO_BPP32_BYTES_PER_PIXEL;
  DEBUG ((DEBUG_INFO, "Reported FrameBufferSize is %u\n", This->Mode->FrameBufferSize));

  ClearScreen (This);
  return EFI_SUCCESS;
}

/*
 * Copy rectangle.
 *
 * This function implements the Blt service of the EFI_GRAPHICS_OUTPUT_PROTOCOL.
 * See the Unified Extensible Firmware Interface (UEFI) specification for
 * details.
 *
 * This:       EFI_GRAPHICS_OUTPUT_PROTOCOL
 * Buffer:     pixel Buffer
 * Sx:         source x-coordinate
 * Sy:         source y-coordinate
 * Dx:         destination x-coordinate
 * Dy:         destination y-coordinate
 * Width:      Width of rectangle
 * Height:     Height of rectangle
 * Delta:      length in bytes of a line in the pixel Buffer (optional)
 * Return:      status code
 */
EFI_STATUS
EFIAPI
GopBlt (
  IN  EFI_GRAPHICS_OUTPUT_PROTOCOL       *This,
  IN  EFI_GRAPHICS_OUTPUT_BLT_PIXEL      *BltBuffer OPTIONAL,
  IN  EFI_GRAPHICS_OUTPUT_BLT_OPERATION  BltOperation,
  IN  UINTN                              SourceX,
  IN  UINTN                              SourceY,
  IN  UINTN                              DestinationX,
  IN  UINTN                              DestinationY,
  IN  UINTN                              Width,
  IN  UINTN                              Height,
  IN  UINTN                              Delta OPTIONAL
  )
{
  UINT8  *VidBuf, *BltBuf, *VidBuf1;
  UINTN  I;

  if ((UINTN)BltOperation >= EfiGraphicsOutputBltOperationMax) {
    return EFI_INVALID_PARAMETER;
  }

  if ((Width == 0) || (Height == 0)) {
    return EFI_INVALID_PARAMETER;
  }

  if (!mDisplayInitialized) {
    InitializeDisplay (This);
  }

  switch (BltOperation) {
    case EfiBltVideoFill:
      BltBuf = (UINT8 *)BltBuffer;

      for (I = 0; I < Height; I++) {
        VidBuf = POS_TO_FB (DestinationX, DestinationY + I);

        SetMem32 (VidBuf, Width * VIDEO_BPP32_BYTES_PER_PIXEL, *(UINT32 *)BltBuf);
      }

      break;

    case EfiBltVideoToBltBuffer:
      if (Delta == 0) {
        Delta = Width * VIDEO_BPP32_BYTES_PER_PIXEL;
      }

      for (I = 0; I < Height; I++) {
        VidBuf = POS_TO_FB (SourceX, SourceY + I);

        BltBuf = (UINT8 *)((UINTN)BltBuffer + (DestinationY + I) * Delta +
                           DestinationX * VIDEO_BPP32_BYTES_PER_PIXEL);

        gBS->CopyMem ((VOID *)BltBuf, (VOID *)VidBuf, VIDEO_BPP32_BYTES_PER_PIXEL * Width);
      }

      break;

    case EfiBltBufferToVideo:
      if (Delta == 0) {
        Delta = Width * VIDEO_BPP32_BYTES_PER_PIXEL;
      }

      for (I = 0; I < Height; I++) {
        VidBuf = POS_TO_FB (DestinationX, DestinationY + I);
        BltBuf = (UINT8 *)((UINTN)BltBuffer + (SourceY + I) * Delta +
                           SourceX * VIDEO_BPP32_BYTES_PER_PIXEL);

        gBS->CopyMem ((VOID *)VidBuf, (VOID *)BltBuf, Width * VIDEO_BPP32_BYTES_PER_PIXEL);
      }

      break;

    case EfiBltVideoToVideo:
      for (I = 0; I < Height; I++) {
        VidBuf  = POS_TO_FB (SourceX, SourceY + I);
        VidBuf1 = POS_TO_FB (DestinationX, DestinationY + I);

        gBS->CopyMem ((VOID *)VidBuf1, (VOID *)VidBuf, Width * VIDEO_BPP32_BYTES_PER_PIXEL);
      }

      break;

    default:
      return EFI_INVALID_PARAMETER;
      break;
  }

  VideoSyncAll (This->Mode->FrameBufferBase, This->Mode->FrameBufferSize);

  return EFI_SUCCESS;
}

STATIC EFI_STATUS
HdmiInstanceContructor (
  OUT HDMI_INSTANCE  **NewInstance
  )
{
  HDMI_INSTANCE  *Instance;

  Instance = AllocateCopyPool (sizeof (HDMI_INSTANCE), &mHdmiTemplate);
  if (Instance == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Instance->Mode.Info = &Instance->ModeInfo;
  Instance->Gop.Mode  = &Instance->Mode;

  *NewInstance = Instance;
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
HdmiGraphicsOutputDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS     Status = EFI_SUCCESS;
  HDMI_INSTANCE  *Instance;

  Status = HdmiInstanceContructor (&Instance);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Install the Graphics Output Protocol and the Device Path
  Status = gBS->InstallMultipleProtocolInterfaces (
                                                   &Instance->Handle,
                                                   &gEfiGraphicsOutputProtocolGuid,
                                                   &Instance->Gop,
                                                   &gEfiDevicePathProtocolGuid,
                                                   &Instance->DevicePath,
                                                   NULL
                                                   );

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "GraphicsOutputDxeInitialize: Can not install the protocol. Exit Status=%r\n", Status));
    // EXIT_ERROR_UNINSTALL_PROTOCOL:

    /* The following function could return an error message,
     * however, to get here something must have gone wrong already,
     * so preserve the original error, I.e. don't change
     * the Status variable, even it fails to uninstall the protocol.
     */
    gBS->UninstallMultipleProtocolInterfaces (
                                              Instance->Handle,
                                              &gEfiGraphicsOutputProtocolGuid,
                                              &Instance->Gop, // Uninstall Graphics Output protocol
                                              &gEfiDevicePathProtocolGuid,
                                              &Instance->DevicePath, // Uninstall device path
                                              NULL
                                              );
  }

  return Status;
}
