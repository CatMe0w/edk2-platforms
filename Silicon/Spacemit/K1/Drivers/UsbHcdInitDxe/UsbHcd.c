/** @file

  Copyright 2017, 2020 NXP
  Copyright 2025, SpacemiT Co., Ltd. All rights reserved.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/NonDiscoverableDeviceRegistrationLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryManagementLib.h>

#include "UsbHcd.h"
#include "GpioLib.h"
#include "UsbPhy.h"

STATIC
VOID
Dwc3SetQuirk (
  IN DWC3  *Dwc3Reg
  )
{
  UINT32  ClearBits, SetBits;

  ClearBits = 0;
  /* snps,dis_u3_susphy_quirk */
  ClearBits |= DWC3_GUSB3PIPECTL_SUSPHY;
  /* snps,dis-del-phy-power-chg-quirk */
  ClearBits |= DWC3_GUSB3PIPECTL_DEPOCHANGE;
  MmioAnd32 ((UINTN)&Dwc3Reg->GUsb3PipeCtl[0], ~ClearBits);

  ClearBits = 0;
  /* snps,dis_enblslpm_quirk */
  ClearBits |= DWC3_GUSB2PHYCFG_ENBLSLPM;
  /* snps,dis_u2_susphy_quirk */
  ClearBits |= DWC3_GUSB2PHYCFG_SUSPHY;
  MmioAnd32 ((UINTN)&Dwc3Reg->GUsb2PhyCfg[0], ~ClearBits);

  SetBits = 0;
  /* snps,dis-tx-ipgap-linecheck-quirk */
  SetBits |= DWC3_GUCTL1_TX_IPGAP_LINECHECK_DIS;
  /* snps,parkmode-disable-ss-quirk */
  SetBits |= DWC3_GUCTL1_PARKMODE_DISABLE_SS;
  MmioOr32 ((UINTN)&Dwc3Reg->GUctl1, SetBits);
}

STATIC
EFI_STATUS
Dwc3CoreInit (
  IN DWC3  *Dwc3Reg
  )
{
  UINT32  Revision;
  UINT32  Reg;
  UINTN   Dwc3Hwparams1;

  Revision = MmioRead32 ((UINTN)&Dwc3Reg->GSnpsId);
  //
  // This should read as 0x5533, ascii of U3(DWC_usb3) followed by revision num
  //
  if ((Revision & DWC3_GSNPSID_MASK) != DWC3_SYNOPSYS_ID) {
    DEBUG (
           (DEBUG_ERROR,
            "This is not a DesignWare USB3 DRD Core, GSnpsId: %x.\n", Revision)
           );
    return EFI_NOT_FOUND;
  }

  Reg  = MmioRead32 ((UINTN)&Dwc3Reg->GCtl);
  Reg &= ~DWC3_GCTL_SCALEDOWN_MASK;
  Reg &= ~DWC3_GCTL_DISSCRAMBLE;

  Dwc3Hwparams1 = MmioRead32 ((UINTN)&Dwc3Reg->GHwParams1);

  if (DWC3_GHWPARAMS1_EN_PWROPT (Dwc3Hwparams1) ==
      DWC3_GHWPARAMS1_EN_PWROPT_CLK)
  {
    Reg &= ~DWC3_GCTL_DSBLCLKGTNG;
  } else {
    DEBUG ((DEBUG_WARN, "No power optimization available.\n"));
  }

  if ((Revision & DWC3_RELEASE_MASK) < DWC3_RELEASE_190a) {
    Reg |= DWC3_GCTL_U2RSTECN;
  }

  MmioWrite32 ((UINTN)&Dwc3Reg->GCtl, Reg);

  return EFI_SUCCESS;
}

STATIC
VOID
Dwc3SetMode (
  IN DWC3    *Dwc3Reg,
  IN UINT32  Mode
  )
{
  MmioAndThenOr32 (
                   (UINTN)&Dwc3Reg->GCtl,
                   ~(DWC3_GCTL_PRTCAPDIR (DWC3_GCTL_PRTCAP_OTG)),
                   DWC3_GCTL_PRTCAPDIR (Mode)
                   );
}

STATIC
EFI_STATUS
XhciCoreInit (
  IN UINTN  UsbReg
  )
{
  EFI_STATUS  Status;
  DWC3        *Dwc3Reg;

  Dwc3Reg = (VOID *)(UsbReg + DWC3_REG_OFFSET);

  /* UTMI 8 mode */
  MmioAndThenOr32 (
                   (UINTN)&Dwc3Reg->GUsb2PhyCfg[0],
                   ~(DWC3_GUSB2PHYCFG_PHYIF_MASK | DWC3_GUSB2PHYCFG_USBTRDTIM_MASK),
                   DWC3_GUSB2PHYCFG_PHYIF (UTMI_PHYIF_8_BIT) | DWC3_GUSB2PHYCFG_USBTRDTIM (USBTRDTIM_UTMI_8_BIT)
                   );

  Dwc3SetQuirk (Dwc3Reg);

  Status = Dwc3CoreInit (Dwc3Reg);
  if (EFI_ERROR (Status)) {
    DEBUG (
           (DEBUG_ERROR, "Dwc3CoreInit Failed for controller 0x%x (0x%r) \n",
            UsbReg, Status)
           );

    return Status;
  }

  Dwc3SetMode (Dwc3Reg, DWC3_GCTL_PRTCAP_HOST);

  return Status;
}

STATIC
EFI_STATUS
MvUsbPhyEnable (
  VOID  *PhyBase
  )
{
  UINT32  Loop = 50 * 1000;
  UINT32  Temp;

  do {
    Temp = MmioRead32 ((UINTN)PhyBase + USB2_PHY_REG01);
    if (Temp & USB2_PHY_REG01_PLL_IS_READY) {
      break;
    }

    MicroSecondDelay (50);
  } while (--Loop);

  if (Loop == 0) {
    DEBUG ((DEBUG_ERROR, "%a: Wait PHY_REG01[PLLREADY] timeout\n", __func__));
    return EFI_DEVICE_ERROR;
  }

  /* release usb2 phy internal reset and enable clock gating */
  MmioWrite32 ((UINTN)PhyBase + USB2_PHY_REG01, 0x60ef);
  MmioWrite32 ((UINTN)PhyBase + USB2_PHY_REG0D, 0x1c);

  MmioAndThenOr32 (
                   (UINTN)PhyBase + USB2_ANALOG_REG14_13,
                   ~(USB2_ANALOG_HSDAC_ISEL_MASK),
                   (USB2_ANALOG_HSDAC_ISEL_15_INC | USB2_ANALOG_HSDAC_IREG_EN)
                   );

  /* auto clear host disc*/
  MmioOr32 ((UINTN)PhyBase + USB2_PHY_REG04, USB2_PHY_REG04_AUTO_CLEAR_DIS);

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
Usb3PhyEnable (
  VOID  *PhyBase
  )
{
  UINT32  Temp;

  // Write initial values to registers
  MmioWrite32 (
               (UINTN)PhyBase + SPACEMIT_COMBPHY_USB_REG1,
               SPACEMIT_COMBPHY_USB_REG1_VAL
               );
  Temp = MmioRead32 ((UINTN)PhyBase + SPACEMIT_COMBPHY_USB_REG2);

  MmioWrite32 (
               (UINTN)PhyBase + SPACEMIT_COMBPHY_USB_REG2,
               SPACEMIT_COMBPHY_USB_REG2_VAL
               );

  MmioWrite32 (
               (UINTN)PhyBase + SPACEMIT_COMBPHY_USB_REG3,
               SPACEMIT_COMBPHY_USB_REG3_VAL
               );
  MmioWrite32 (
               (UINTN)PhyBase + SPACEMIT_COMBPHY_USB_REG4,
               SPACEMIT_COMBPHY_USB_REG4_VAL
               );

  /* Wait for PLL to be ready */
  UINT32  Loops = 50 * SPACEMIT_COMBPHY_WAIT_TIMEOUT;

  do {
    Temp = MmioRead32 ((UINTN)PhyBase + SPACEMIT_COMBPHY_USB_PLL_REG);
    if ((Temp & SPACEMIT_COMBPHY_USB_PLL_MASK) ==
        SPACEMIT_COMBPHY_USB_PLL_VAL)
    {
      break;
    }

    MicroSecondDelay (50);
  } while (--Loops);

  if (Loops == 0) {
    DEBUG ((DEBUG_ERROR, "%a: USB3 PHY PLL init timeout!\n", __func__));
    return EFI_TIMEOUT;
  }

  /* Update LFPS threshold */
  MmioAndThenOr32 ((UINTN)PhyBase + 0x58, ~(0x7 << 8), (0x3 << 8));

  return EFI_SUCCESS;
}

VOID
UsbGpioEnable (
  VOID
  )
{
  UINT8            Port, I;
  GPIO_Pin_Config  config[][3] = {
    // TODO: Only Support MUSE-Pi, MUSE-Pi2 with this config.
    {
      { 127, GPIO_127,   MUX_MODE0 },
      { 123, GPIO_123,   MUX_MODE0 },
      { 79,  PINID (79), MUX_MODE0 },
    },
  };

  GpioEnableConfig (config, Port, I);
}

EFIAPI
EFI_STATUS
InitializeXhciController (
  IN NON_DISCOVERABLE_DEVICE  *This
  )
{
  EFI_STATUS            Status;
  EFI_PHYSICAL_ADDRESS  UsbReg = This->Resources->AddrRangeMin;

  DEBUG ((DEBUG_ERROR, "XHCI: Initialize DWC3 at 0x%lX\n", UsbReg));

  Status = XhciCoreInit (UsbReg);

  if (EFI_ERROR (Status)) {
    DEBUG (
           (DEBUG_ERROR,
            "XHCI: Controller init Failed for 0x%lX (0x%r)\n", UsbReg, Status)
           );
    return EFI_DEVICE_ERROR;
  }

  return EFI_SUCCESS;
}

STATIC
VOID
RegisterXhc (
  UINT64  XhciControllerAddr
  )
{
  EFI_STATUS  Status;

  Status = RegisterNonDiscoverableMmioDevice (
                                              NonDiscoverableDeviceTypeXhci,
                                              NonDiscoverableDeviceDmaTypeNonCoherent,
                                              InitializeXhciController,
                                              NULL,
                                              1,
                                              XhciControllerAddr,
                                              DWC3_XHCI_REGS_SIZE
                                              );
  if (EFI_ERROR (Status)) {
    DEBUG (
           (DEBUG_ERROR, "Failed to register EHCI device 0x%x, error 0x%r \n",
            XhciControllerAddr, Status)
           );
  }
}

STATIC
VOID
RegisterEhc (
  UINT64  EhciControllerAddr
  )
{
  EFI_STATUS  Status;

  Status = RegisterNonDiscoverableMmioDevice (
                                              NonDiscoverableDeviceTypeEhci,
                                              NonDiscoverableDeviceDmaTypeNonCoherent,
                                              NULL,
                                              NULL,
                                              1,
                                              EhciControllerAddr,
                                              MV_EHCI_REGS_SIZE
                                              );
  if (EFI_ERROR (Status)) {
    DEBUG (
           (DEBUG_ERROR, "Failed to register EHCI device 0x%x, error 0x%r \n",
            EhciControllerAddr, Status)
           );
  }
}

/**
  This function gets registered as a callback to perform USB controller
intialization

  @param  Event         Event whose notification function is being invoked.
  @param  Context       Pointer to the notification function's context.

**/
VOID EFIAPI
UsbEndOfDxeCallback (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  UINT64      XhciControllerAddr;
  UINT64      Ehci0ControllerAddr, Ehci1ControllerAddr;
  BOOLEAN     Usb0Enabled, Usb1Enabled, Usb2Enabled, Usb3Enabled;
  EFI_STATUS  Status;

  gBS->CloseEvent (Event);

  Ehci0ControllerAddr = PcdGet64 (PcdUsb0BaseAddr);
  Ehci1ControllerAddr = PcdGet64 (PcdUsb1BaseAddr);
  XhciControllerAddr  = PcdGet64 (PcdUsb3BaseAddr);
  Usb0Enabled         = PcdGetBool (PcdUsb0Enable);
  Usb1Enabled         = PcdGetBool (PcdUsb1Enable);
  Usb2Enabled         = PcdGetBool (PcdUsb2Enable);
  Usb3Enabled         = PcdGetBool (PcdUsb3Enable);

  MapRegToGcdMmioSpace (K1_MFPR_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K1_APMU_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K1_MPMU_BASE, SIZE_4KB);
  MapRegToGcdMmioSpace (K1X_GPIO_BASE, SIZE_4KB);

  MapRegToGcdMmioSpace (PcdGet64 (PcdUsb0PhyBaseAddr), SIZE_4KB);
  MapRegToGcdMmioSpace (PcdGet64 (PcdUsb1PhyBaseAddr), SIZE_4KB);
  MapRegToGcdMmioSpace (PcdGet64 (PcdUsb2PhyBaseAddr), SIZE_4KB);
  MapRegToGcdMmioSpace (PcdGet64 (PcdUsb3PhyBaseAddr), SIZE_4KB);
  MapRegToGcdMmioSpace (PcdGet64 (PcdCombPhySelAddr) & ~(0xFFF), SIZE_4KB);

  MapRegToGcdMmioSpace (XhciControllerAddr, SIZE_64KB);
  MapRegToGcdMmioSpace (Ehci0ControllerAddr, SIZE_64KB);
  MapRegToGcdMmioSpace (Ehci1ControllerAddr, SIZE_64KB);

  //
  // Resets and clocks
  //

  if (Usb0Enabled) {
    MmioOr32 (K1X_APMU_BASE + 0x5c, BIT1);
    MicroSecondDelay (10);
    MmioOr32 (K1X_APMU_BASE + 0x5c, BIT0);

    Status = MvUsbPhyEnable ((VOID *)PcdGet64 (PcdUsb1PhyBaseAddr));
    if (Status != EFI_SUCCESS) {
      return;
    }

    RegisterEhc (Ehci0ControllerAddr);
  }

  if (Usb1Enabled) {
    MmioOr32 (K1X_APMU_BASE + 0x5c, BIT5);
    MicroSecondDelay (10);
    MmioOr32 (K1X_APMU_BASE + 0x5c, BIT4);

    Status = MvUsbPhyEnable ((VOID *)PcdGet64 (PcdUsb1PhyBaseAddr));
    if (Status != EFI_SUCCESS) {
      return;
    }

    RegisterEhc (Ehci1ControllerAddr);
  }

  if (Usb2Enabled || Usb3Enabled) {
    /* USB3 Clk, Rst */
    MmioOr32 (K1X_APMU_BASE + 0x5c, BIT8);
    // MmioAnd32(K1X_APMU_BASE + 0x5c, ~(BIT9 | BIT10 | BIT11));
    MicroSecondDelay (10);
    MmioOr32 (K1X_APMU_BASE + 0x5c, (BIT9 | BIT10 | BIT11));

    if (Usb3Enabled) {
      /* Set Pipe3 Combphy to USB3 mode */
      // MmioAnd32((UINTN)PcdGet64(PcdCombPhySelAddr), ~SPACEMIT_COMBPHY_MODE_SEL);
      MmioOr32 ((UINTN)PcdGet64 (PcdCombPhySelAddr), SPACEMIT_COMBPHY_MODE_SEL);

      /* USB3&PCIE0 Phy Shared Rst */
      MmioAndThenOr32 (K1X_APMU_BASE + 0x3cc, BIT3 | BIT4 | BIT5, BIT8);
      MmioAndThenOr32 (K1X_APMU_BASE + 0x3cc, ~BIT8, BIT3 | BIT4 | BIT5);

      /* Enable USB PHYs */
      Status = Usb3PhyEnable ((VOID *)PcdGet64 (PcdUsb3PhyBaseAddr));
      if (Status != EFI_SUCCESS) {
        return;
      }
    }

    Status = MvUsbPhyEnable ((VOID *)PcdGet64 (PcdUsb2PhyBaseAddr));
    if (Status != EFI_SUCCESS) {
      return;
    }

    RegisterXhc (XhciControllerAddr);
  }

  UsbGpioEnable ();
}

/**
  The Entry Point of module. It follows the standard UEFI driver model.

  @param[in] ImageHandle   The firmware allocated handle for the EFI image.
  @param[in] SystemTable   A pointer to the EFI System Table.

  @retval EFI_SUCCESS      The entry point is executed successfully.
  @retval other            Some error occurs when executing this entry point.

**/
EFI_STATUS
EFIAPI
InitializeUsbHcd (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   EndOfDxeEvent;

  Status =
    gBS->CreateEventEx (
                        EVT_NOTIFY_SIGNAL,
                        TPL_CALLBACK,
                        UsbEndOfDxeCallback,
                        NULL,
                        &gEfiEndOfDxeEventGroupGuid,
                        &EndOfDxeEvent
                        );

  return Status;
}
