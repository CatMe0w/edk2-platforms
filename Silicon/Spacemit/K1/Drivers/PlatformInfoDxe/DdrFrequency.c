/** @file
*
*  Copyright (c) 2025, Spacemit Limited. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include "PlatformInfoDxe.h"

#define MAX_FREQ_LV  7

#define AP_ALLOW_FREQ_CHG        BIT18
#define MC_REG_TABLE_EN          BIT10
#define AP_DCLK_FC_DONE_INT_MSK  BIT15

#define PMUAP_REG(n)  (K1_APMU_BASE + n)
#define PMU_CC_CP  PMUAP_REG(0x000)
/* sub-bits of PMU_CC_AP */
#define CP_RD_ST_CLEAR  BIT31

#define PMU_CC_AP  PMUAP_REG(0x004)
/* sub-bits of PMU_CC_AP */
#define AP_RD_ST_CLEAR     BIT31
#define AP_ALLOW_FREQ_CHG  BIT18

#define PMU_DEBUG_REG  PMUAP_REG(0x088)
/* sub-bits of PMU_DEBUG_REG */
#define AP_WFI_FC       BIT22
#define CP_WFI_FC       BIT21
#define AP_IDLE_IND     BIT12
#define CP_IDLE_IND     BIT11
#define AP_CLK_OFF_ACK  BIT4
#define CP_CLK_OFF_ACK  BIT3
#define MC_HALT         BIT2
#define AP_HALT         BIT1
#define CP_HALT         BIT0

#define PMU_AP_IMR  PMUAP_REG(0x098)
/* sub-bits of  */
#define AP_DCLK_FC_DONE_INT_MSK  BIT15
#define DCLK_FC_DONE_INT_MSK     BIT4

#define PMU_AP_ISR  PMUAP_REG(0x0a0)
/* sub-bits of  */
#define AP_DCLK_FC_DONE_INT_STS  BIT15
#define DCLK_FC_DONE_INT_STS     BIT4
#define AP_FC_STS                BIT1

#define PMU_MC_HW_SLP_TYPE  PMUAP_REG(0x0b0)
/* sub-bits of PMU_MC_HW_SLP_TYPE */
#define MC_REG_TABLE_EN  BIT10

#define DFC_AP  PMUAP_REG(0x180)
/* sub-bits of DFC_AP */
#define DFC_FREQ_LV  0x1
#define DFC_REQ      BIT0

#define DFC_STATUS  PMUAP_REG(0x188)
/* sub-bits of DFC_STATUS */
#define DFC_CAUSE_SHIFT  0x7
#define DFC_STS          BIT0

#define DFC_LEVEL_0  PMUAP_REG(0x190)
/* sub-bits of  */
#define dfc_level_reg(n)  (DFC_LEVEL_0 + (n << 2))

#define FC_LOCK_STATUS  PMUAP_REG(0x334)
/* sub-bits of FC_LOCK_STATUS */
#define CP_RD_STATUS  BIT1
#define AP_RD_STATUS  BIT0

#define DDR_BYPASS_26M   26
#define DDR_BYPASS_312M  312
#define DDR_BYPASS_416M  416

#define DDR_BASE         0xc0000000
#define DDR_MR_DATA      (DDR_BASE + 0x370)
#define DDR_MR_REG       (DDR_BASE + 0x24)
#define DDR_RFSH_TIMING  (DDR_BASE + 0x394)

#define DDR_FP_NUM   4
#define DDR_PLL_NUM  3

/* AquilaC DDR */
typedef enum {
  DPLL_DIV1,
  DPLL_DIV2,
  DPLL_DIV3,
  DPLL_DIV4,
} PLL_DIV_V2;

typedef enum {
  DPLL_PLL2,
  DPLL_PLL1,
  DPLL_PLL_BYPASS,
} PLL_SEL_V2;

typedef struct {
  UINT32    FreqLevel;
  UINT32    McTimingNum;
  UINT32    PLLSel;
  UINT32    PLLDiv;
  UINT32    DclkPdiv;
  UINT32    DataRate;
  UINT32    HighFreq;
  UINT32    VolLevel;
} DFC_LEVEL_CONFIG;

typedef union {
  struct {
    UINT32    VolLevel : 4;
    UINT32    McTimingNum : 2;
    UINT32    HighFreq : 1;
    UINT32    PLLOff : 1;
    UINT32    PLLSel : 1;
    UINT32    Kvco : 3;
    UINT32    PLLBypass : 1;
    UINT32    DclkPdiv : 1;
    UINT32    PLLDiv : 2;
    UINT32    PLLFbdiv : 7;
    UINT32    BandSel : 1;
    UINT32    PLLFrcdiv : 8;
  } Bit;
  UINT32    Ctrl;
} DFC_LEVEL_CTRL;

STATIC DFC_LEVEL_CONFIG  FreqLevels[MAX_FREQ_LV] =
{
  /*    fp 0 == fp 1 just fill in the blanks */
  { 0, 0, DPLL_PLL1, DPLL_DIV4, DPLL_DIV1, 600,  0, 0 },
  { 1, 0, DPLL_PLL1, DPLL_DIV4, DPLL_DIV1, 600,  0, 0 },
  { 2, 0, DPLL_PLL1, DPLL_DIV3, DPLL_DIV1, 800,  0, 0 },
  { 3, 0, DPLL_PLL2, DPLL_DIV3, DPLL_DIV1, 1066, 0, 0 },
  { 4, 0, DPLL_PLL1, DPLL_DIV2, DPLL_DIV1, 1200, 0, 1 },
  { 5, 1, DPLL_PLL2, DPLL_DIV2, DPLL_DIV1, 1600, 0, 2 },
  { 6, 2, DPLL_PLL1, DPLL_DIV1, DPLL_DIV1, 2400, 1, 3 }
};

STATIC
VOID
UpdateDfcLevelArray (
  IN PLATFORM_INFO_PROTOCOL  *This
  )
{
  UINT32  I, DdrConfig, DdrPll1;

  /*
  DDR controller has two sources for clock, DDR PLL1 and DDR PLL2
  PLL2 is fixed at 1600Mhz, PLL1 is set to 1333MHz when datarate is 2666 MT/s
  otherwise PLL1 is set to 1200Mhz
  */
  if ((2666 != FreqLevels[ARRAY_SIZE (FreqLevels) - 1].DataRate)
      && !EFI_ERROR (
                     This->GetPlatformInfo (
                                            This,
                                            "ddr_datarate",
                                            &DdrConfig,
                                            sizeof (DdrConfig)
                                            )
                     )
      && (2666 == DdrConfig))
  {
    DdrPll1 = 1333;
    for (I = 0; I < ARRAY_SIZE (FreqLevels); I++) {
      if (DPLL_PLL1 == FreqLevels[I].PLLSel) {
        FreqLevels[I].DataRate =  (DdrPll1 * 2) / (FreqLevels[I].PLLDiv + 1);
      }
    }
  }
}

STATIC
INT32
GetCurFreqLevel (
  VOID
  )
{
  UINT32  Level = MmioRead32 (DFC_STATUS);

  Level = (Level >> 1) & 0x7;

  return Level;
}

STATIC
INT32
FindDatarateFreqLevel (
  UINT32  DataRate
  )
{
  INT32  I;

  for (I = ARRAY_SIZE (FreqLevels) - 1; I >= 0; I--) {
    if (DataRate >= FreqLevels[I].DataRate) {
      return FreqLevels[I].FreqLevel;
    }
  }

  return FreqLevels[1].FreqLevel;
}

STATIC
VOID
ConfigCore (
  VOID
  )
{
  UINT32  Val;

  /* ap allow freq-change voting */
  Val  = MmioRead32 (PMU_CC_AP);
  Val |= AP_ALLOW_FREQ_CHG;
  MmioWrite32 (PMU_CC_AP, Val);

  /* enable FFC DDR clock change */
  Val  = MmioRead32 (PMU_MC_HW_SLP_TYPE);
  Val &= ~MC_REG_TABLE_EN;
  MmioWrite32 (PMU_MC_HW_SLP_TYPE, Val);
}

/* enable/disable ddr frequency change done interrupt */
STATIC
VOID
EnableDfcInt (
  BOOLEAN  Enable
  )
{
  UINT32  Val;

  Val = MmioRead32 (PMU_AP_IMR);
  if (Enable) {
    Val |= AP_DCLK_FC_DONE_INT_MSK;
  } else {
    Val &= ~AP_DCLK_FC_DONE_INT_MSK;
  }

  MmioWrite32 (PMU_AP_IMR, Val);
}

/* clear ddr frequency change done interrupt status*/
STATIC
VOID
ClearDfcIntStatus (
  VOID
  )
{
  UINT32  Val;

  Val  = MmioRead32 (PMU_AP_ISR);
  Val &= ~(AP_DCLK_FC_DONE_INT_STS | AP_FC_STS);
  MmioWrite32 (PMU_AP_ISR, Val);
}

STATIC
EFI_STATUS
ChangeDdrcFreq (
  UINT32  Level
  )
{
  UINT32  Timeout;

  if (Level >= MAX_FREQ_LV) {
    DEBUG ((DEBUG_ERROR, "%a: invalid %d freq Level\n", __func__, Level));
    return EFI_INVALID_PARAMETER;
  }

  /* check if dfc in progress */
  Timeout = 1000;
  while (--Timeout) {
    if (!(MmioRead32 (DFC_STATUS) & DFC_STS)) {
      break;
    }

    gBS->Stall (10);
  }

  if (!Timeout) {
    DEBUG (
           (DEBUG_ERROR, "%a: another dfc is in pregress. status:0x%x\n",
            __func__, MmioRead32 (DFC_STATUS))
           );
    return EFI_TIMEOUT;
  }

  /* trigger frequence change */
  MmioWrite32 (DFC_AP, ((Level & 0x7) << DFC_FREQ_LV) | DFC_REQ);

  Timeout = 1000;
  while (--Timeout) {
    gBS->Stall (10);
    if (!(MmioRead32 (DFC_STATUS) & DFC_STS)) {
      break;
    }
  }

  if (!Timeout) {
    DEBUG ((DEBUG_ERROR, "dfc error! status:0x%x\n", MmioRead32 (DFC_STATUS)));
    return EFI_TIMEOUT;
  }

  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
WaitFreqChangeDone (
  VOID
  )
{
  UINT32  Val, Timeout = 100;

  while (--Timeout) {
    gBS->Stall (10);
    Val = MmioRead32 (PMU_AP_ISR);
    if (Val & AP_DCLK_FC_DONE_INT_STS) {
      break;
    }
  }

  if (!Timeout) {
    DEBUG ((DEBUG_ERROR, "%a: Timeout! can not wait dfc done interrupt\n", __func__));
    return EFI_TIMEOUT;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
ChangeDdrDatarate (
  IN PLATFORM_INFO_PROTOCOL  *This,
  IN CHAR8                   *Name,
  IN VOID                    *Info,
  IN UINTN                   InfoSize
  )
{
  EFI_STATUS  Status;
  INT32       FreqCurr, FreqLevel;
  UINT32      DataRate;

  UpdateDfcLevelArray (This);

  DataRate  = (UINT32)(UINTN)Info;
  FreqCurr  = GetCurFreqLevel ();
  FreqLevel = FindDatarateFreqLevel (DataRate);

  if (FreqCurr == FreqLevel) {
    /* dram frequency is same as the target already */
    return EFI_SUCCESS;
  }

  ConfigCore ();

  /* request change begin */
  EnableDfcInt (TRUE);
  Status = ChangeDdrcFreq (FreqLevel);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: ChangeDdrcFreq fail. Status = %r\n", __func__, Status));
    return Status;
  }

  /* wait for frequency change done */
  Status = WaitFreqChangeDone ();
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "%a: WaitFreqChangeDone Timeout. Status = %r\n", __func__, Status));
    return Status;
  }

  ClearDfcIntStatus ();
  EnableDfcInt (FALSE);

  DEBUG ((DEBUG_INFO, "Change DDR data rate to %dMT/s\n", FreqLevels[GetCurFreqLevel ()].DataRate));

  return Status;
}
