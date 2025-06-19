/**
*
*  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Library/BaseMemoryLib.h>
#include <Library/UefiRuntimeLib.h>
#include <Library/MemoryManagementLib.h>
#include <Uefi/UefiBaseType.h>

#include "K1xGpioDxe.h"

// Global variables
STATIC K1X_GPIO  *mGpioInstance;

// Device path template
STATIC CONST struct {
  VENDOR_DEVICE_PATH          Vendor;
  EFI_DEVICE_PATH_PROTOCOL    End;
} mDevicePathTemplate = {
  {
    {
      HARDWARE_DEVICE_PATH,
      HW_VENDOR_DP,
      {
        (UINT8)(sizeof (VENDOR_DEVICE_PATH)),
        (UINT8)((sizeof (VENDOR_DEVICE_PATH)) >> 8),
      },
    },
    // Use driver GUID
    K1X_GPIO_DEVICE_GUID
  },
  {
    END_DEVICE_PATH_TYPE,
    END_ENTIRE_DEVICE_PATH_SUBTYPE,
    {
      (UINT8)(sizeof (EFI_DEVICE_PATH_PROTOCOL)),
      (UINT8)((sizeof (EFI_DEVICE_PATH_PROTOCOL)) >> 8),
    },
  }
};

/**
 * Get GPIO register base address
 *
 * @param[in]  Bank          GPIO bank number
 *
 * @retval     Register base address, or NULL if Bank is invalid
 */
STATIC
K1X_GPIO_REGISTERS *
GetGpioBase (
  IN UINTN  Bank
  )
{
  UINTN               BaseAddress;
  STATIC CONST UINTN  BankOffset[K1X_GPIO_BANK_COUNT] = {
    K1X_GPIO_BANK0_OFFSET,
    K1X_GPIO_BANK1_OFFSET,
    K1X_GPIO_BANK2_OFFSET,
    K1X_GPIO_BANK3_OFFSET
  };

  if (Bank >= K1X_GPIO_BANK_COUNT) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Invalid GPIO bank %d\n", Bank));
    return NULL;
  }

  BaseAddress = PcdGet64 (PcdGpioControllerBase);
  return (K1X_GPIO_REGISTERS *)(BaseAddress + BankOffset[Bank]);
}

/**
  Map GPIO controller MMIO regions to GCD space.

  @retval None
**/
STATIC
VOID
GpioMmioRemap (
  VOID
  )
{
  // Map GPIO controller registers to MMIO space
  MapRegToGcdMmioSpace (PcdGet64 (PcdGpioControllerBase), SIZE_4KB);
  MapRegToGcdMmioSpace (K1_MFPR_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K1_APB_CLOCK, SIZE_4KB);
}

/**
  Init GPIO controller clock and release the reset.

  @retval None
**/
STATIC
VOID
GpioHwInit (
  VOID
  )
{
  // release reset for GPIO controller
  MmioAnd32 (K1_APBC_GPIO_CLK_RST, ~0x03);
  // enable clock for GPIO controller
  MmioAndThenOr32 (K1_APBC_GPIO_CLK_RST, ~0x03, 0x03);
}

/**
 * Get GPIO state
 *
 * @param[in]  This          GPIO protocol instance
 * @param[in]  Gpio          GPIO pin number
 * @param[out] Value         GPIO state
 *
 * @retval EFI_SUCCESS       Operation successful
 * @retval EFI_INVALID_PARAMETER Invalid parameter
 */
STATIC
EFI_STATUS
EFIAPI
K1xGpioGet (
  IN  EMBEDDED_GPIO      *This,
  IN  EMBEDDED_GPIO_PIN  Gpio,
  OUT UINTN              *Value
  )
{
  K1X_GPIO_REGISTERS  *GpioRegBank;
  UINTN               GpioPin;
  UINT32              RegValue;

  if (Value == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  GpioPin = (UINTN)Gpio;
  if (GpioPin >= K1X_MAX_GPIO) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Invalid GPIO %d\n", GpioPin));
    return EFI_INVALID_PARAMETER;
  }

  GpioRegBank = GetGpioBase (GPIO_TO_REG (GpioPin));
  if (GpioRegBank == NULL) {
    return EFI_DEVICE_ERROR;
  }

  // Read GPIO state
  RegValue = MmioRead32 ((UINTN)&GpioRegBank->gplr);

  // Return GPIO state
  *Value = (RegValue & GPIO_TO_BIT (GpioPin)) ? 1 : 0;

  return EFI_SUCCESS;
}

/**
 * Set GPIO mode
 *
 * @param[in]  This          GPIO protocol instance
 * @param[in]  Gpio          GPIO pin number
 * @param[in]  Mode          GPIO mode
 *
 * @retval EFI_SUCCESS       Operation successful
 * @retval EFI_INVALID_PARAMETER Invalid parameter
 * @retval EFI_UNSUPPORTED   Unsupported mode
 */
STATIC
EFI_STATUS
EFIAPI
K1xGpioSet (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  IN  EMBEDDED_GPIO_MODE  Mode
  )
{
  K1X_GPIO_REGISTERS  *GpioRegBank;
  UINTN               GpioPin;

  GpioPin = (UINTN)Gpio;
  if (GpioPin >= K1X_MAX_GPIO) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Invalid GPIO %d\n", GpioPin));
    return EFI_INVALID_PARAMETER;
  }

  GpioRegBank = GetGpioBase (GPIO_TO_REG (GpioPin));
  if (GpioRegBank == NULL) {
    return EFI_DEVICE_ERROR;
  }

  switch (Mode) {
    case GPIO_MODE_INPUT:
      // Set as input
      MmioWrite32 ((UINTN)&GpioRegBank->gcdr, GPIO_TO_BIT (GpioPin));
      break;

    case GPIO_MODE_OUTPUT_0:
      // Set as output
      MmioWrite32 ((UINTN)&GpioRegBank->gsdr, GPIO_TO_BIT (GpioPin));
      // Set output to low
      MmioWrite32 ((UINTN)&GpioRegBank->gpcr, GPIO_TO_BIT (GpioPin));
      break;

    case GPIO_MODE_OUTPUT_1:
      // Set as output
      MmioWrite32 ((UINTN)&GpioRegBank->gsdr, GPIO_TO_BIT (GpioPin));
      // Set output to high
      MmioWrite32 ((UINTN)&GpioRegBank->gpsr, GPIO_TO_BIT (GpioPin));
      break;

    default:
      DEBUG ((DEBUG_ERROR, "K1X GPIO: Unsupported mode %d for GPIO %d\n", Mode, GpioPin));
      return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

/**
 * Get GPIO mode
 *
 * @param[in]  This          GPIO protocol instance
 * @param[in]  Gpio          GPIO pin number
 * @param[out] Mode          GPIO mode
 *
 * @retval EFI_SUCCESS       Operation successful
 * @retval EFI_INVALID_PARAMETER Invalid parameter
 */
STATIC
EFI_STATUS
EFIAPI
K1xGpioGetMode (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  OUT EMBEDDED_GPIO_MODE  *Mode
  )
{
  K1X_GPIO_REGISTERS  *GpioRegBank;
  UINTN               GpioPin;
  UINT32              DirValue;
  UINT32              LevelValue;

  if (Mode == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  GpioPin = (UINTN)Gpio;
  if (GpioPin >= K1X_MAX_GPIO) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Invalid GPIO %d\n", GpioPin));
    return EFI_INVALID_PARAMETER;
  }

  GpioRegBank = GetGpioBase (GPIO_TO_REG (GpioPin));
  if (GpioRegBank == NULL) {
    return EFI_DEVICE_ERROR;
  }

  // Read direction register
  DirValue = MmioRead32 ((UINTN)&GpioRegBank->gpdr);

  if (!(DirValue & GPIO_TO_BIT (GpioPin))) {
    // Input mode
    *Mode = GPIO_MODE_INPUT;
  } else {
    // Output mode, read level
    LevelValue = MmioRead32 ((UINTN)&GpioRegBank->gplr);

    if (LevelValue & GPIO_TO_BIT (GpioPin)) {
      // Output high
      *Mode = GPIO_MODE_OUTPUT_1;
    } else {
      // Output low
      *Mode = GPIO_MODE_OUTPUT_0;
    }
  }

  return EFI_SUCCESS;
}

/**
 * Set GPIO pull-up/pull-down
 *
 * @param[in]  This          GPIO protocol instance
 * @param[in]  Gpio          GPIO pin number
 * @param[in]  Pull          GPIO pull-up/pull-down
 *
 * @retval EFI_SUCCESS       Operation successful
 * @retval EFI_INVALID_PARAMETER Invalid parameter
 * @retval EFI_UNSUPPORTED   Unsupported on this hardware
 */
STATIC
EFI_STATUS
EFIAPI
K1xGpioSetPull (
  IN  EMBEDDED_GPIO       *This,
  IN  EMBEDDED_GPIO_PIN   Gpio,
  IN  EMBEDDED_GPIO_PULL  Pull
  )
{
  UINTN  MfpReg;
  UINTN  GpioPin;

  GpioPin = (UINTN)Gpio;
  if (GpioPin >= K1X_MAX_GPIO) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Invalid GPIO %d\n", GpioPin));
    return EFI_INVALID_PARAMETER;
  }

  MfpReg = K1_MFPR_BASE + MFPR_REG_ADDR (GpioPin);

  switch (Pull) {
    case GPIO_PULL_UP:
      MmioAndThenOr32 (MfpReg, ~MFP_PULL_MASK, MFP_PULL_UP);
      break;

    case GPIO_PULL_DOWN:
      MmioAndThenOr32 (MfpReg, ~MFP_PULL_MASK, MFP_PULL_DOWN);
      break;

    case GPIO_PULL_NONE:
      MmioAndThenOr32 (MfpReg, ~MFP_PULL_MASK, MFP_PULL_DIS);
      break;

    default:
      DEBUG ((DEBUG_ERROR, "%a: Unsupported pull operation %d for GPIO %d\n", __func__, Pull, GpioPin));
      return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

/**
 * Driver entry point
 *
 * @param[in]  ImageHandle   Image handle
 * @param[in]  SystemTable   Pointer to system table
 *
 * @retval EFI_SUCCESS       Driver initialized successfully
 * @retval Others            Failed to initialize driver
 */
EFI_STATUS
EFIAPI
K1xGpioDxeInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                Status;
  EFI_DEVICE_PATH_PROTOCOL  *GpioDevicePath;
  UINTN                     ControllerCount;

  DEBUG ((DEBUG_INFO, "K1X GPIO: Driver entry point called\n"));
  GpioMmioRemap ();
  GpioHwInit ();

  // Set controller count to 1
  ControllerCount = 1;

  DEBUG ((DEBUG_INFO, "K1X GPIO: Controller count: %d\n", ControllerCount));
  DEBUG ((DEBUG_INFO, "K1X GPIO: Pin count: %d\n", K1X_MAX_GPIO));

  // Create device path
  GpioDevicePath = DuplicateDevicePath ((EFI_DEVICE_PATH_PROTOCOL *)&mDevicePathTemplate);
  if (GpioDevicePath == NULL) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Failed to create device path\n"));
    return EFI_OUT_OF_RESOURCES;
  }

  DEBUG ((DEBUG_INFO, "K1X GPIO: Device path created successfully\n"));

  // Allocate GPIO instance
  mGpioInstance = AllocateZeroPool (sizeof (K1X_GPIO));
  if (mGpioInstance == NULL) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Failed to allocate GPIO instance\n"));
    FreePool (GpioDevicePath);
    return EFI_OUT_OF_RESOURCES;
  }

  // Allocate SoC GPIO configuration
  mGpioInstance->SoCGpio = AllocateZeroPool (sizeof (K1X_GPIO_CONTROLLER_CONFIG) * ControllerCount);
  if (mGpioInstance->SoCGpio == NULL) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Failed to allocate SoC GPIO configuration\n"));
    FreePool (mGpioInstance);
    mGpioInstance = NULL;
    FreePool (GpioDevicePath);
    return EFI_OUT_OF_RESOURCES;
  }

  // Initialize GPIO instance
  mGpioInstance->Signature       = K1X_GPIO_SIGNATURE;
  mGpioInstance->GpioDeviceCount = ControllerCount;

  // Initialize SoC GPIO configuration
  mGpioInstance->SoCGpio[0].RegisterBase      = PcdGet64 (PcdGpioControllerBase);
  mGpioInstance->SoCGpio[0].InternalGpioCount = K1X_MAX_GPIO;

  DEBUG (
         (DEBUG_INFO, "K1X GPIO: Controller[0] base: 0x%lx, pins: %d\n",
          mGpioInstance->SoCGpio[0].RegisterBase,
          mGpioInstance->SoCGpio[0].InternalGpioCount)
         );

  // Initialize GPIO protocol
  mGpioInstance->GpioProtocol.Get     = K1xGpioGet;
  mGpioInstance->GpioProtocol.Set     = K1xGpioSet;
  mGpioInstance->GpioProtocol.GetMode = K1xGpioGetMode;
  mGpioInstance->GpioProtocol.SetPull = K1xGpioSetPull;

  DEBUG ((DEBUG_INFO, "K1X GPIO: Protocol initialized\n"));

  // Install protocols
  Status = gBS->InstallMultipleProtocolInterfaces (
                                                   &(mGpioInstance->Handle),
                                                   &gEmbeddedGpioProtocolGuid,
                                                   &(mGpioInstance->GpioProtocol),
                                                   &gEfiDevicePathProtocolGuid,
                                                   GpioDevicePath,
                                                   NULL
                                                   );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "K1X GPIO: Failed to install protocols: %r\n", Status));
    goto ErrInstallProtocol;
  }

  DEBUG ((DEBUG_INFO, "K1X GPIO: Protocols installed successfully on handle 0x%p\n", mGpioInstance->Handle));

  DEBUG ((DEBUG_INFO, "K1X GPIO: Driver initialized successfully\n"));
  return EFI_SUCCESS;

ErrInstallProtocol:
  FreePool (mGpioInstance->SoCGpio);
  FreePool (mGpioInstance);
  mGpioInstance = NULL;
  FreePool (GpioDevicePath);

  return Status;
}
