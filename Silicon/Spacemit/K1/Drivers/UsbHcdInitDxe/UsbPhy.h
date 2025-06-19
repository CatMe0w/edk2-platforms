/** @file

  Copyright 2025, SpacemiT Co., Ltd.

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef USBPHY_H_
#define USBPHY_H_

#include <Base.h>

/* USB2 PHY */
#define USB2_PHY_REG01                 0x4
#define USB2_PHY_REG01_PLL_IS_READY    (0x1 << 0)
#define USB2_PHY_REG04                 0x10
#define USB2_PHY_REG04_EN_HSTSOF       (0x1 << 0)
#define USB2_PHY_REG04_AUTO_CLEAR_DIS  (0x1 << 2)
#define USB2_PHY_REG08                 0x20
#define USB2_PHY_REG08_DISCON_DET      (0x1 << 9)
#define USB2_PHY_REG0D                 0x34
#define USB2_PHY_REG40                 0x40
#define USB2_PHY_REG40_CLR_DISC        (0x1 << 0)
#define USB2_PHY_REG26                 0x98
#define USB2_PHY_REG22                 0x88
#define USB2_CFG_FORCE_CDRCLK          (0x1 << 6)
#define USB2_PHY_REG06                 0x18
#define USB2_CFG_HS_SRC_SEL            (0x1 << 0)
#define USB2_ANALOG_REG14_13           0xa4
#define USB2_ANALOG_HSDAC_IREG_EN      (0x1 << 4)
#define USB2_ANALOG_HSDAC_ISEL_MASK    (0xf)
#define USB2_ANALOG_HSDAC_ISEL_11_INC  (0xb)
#define USB2_ANALOG_HSDAC_ISEL_25_INC  (0xf)
#define USB2_ANALOG_HSDAC_ISEL_15_INC  (0xc)
#define USB2_ANALOG_HSDAC_ISEL_17_INC  (0xd)
#define USB2_ANALOG_HSDAC_ISEL_22_INC  (0xe)

/* USB3 PHY */
#define SPACEMIT_COMBPHY_WAIT_TIMEOUT            1000
#define SPACEMIT_COMBPHY_MODE_SEL                BIT3
#define SPACEMIT_COMBPHY_USB_REG1                0x68
#define SPACEMIT_COMBPHY_USB_REG1_VAL            0x0
#define SPACEMIT_COMBPHY_USB_REG2                (0x12 << 2)
#define SPACEMIT_COMBPHY_USB_REG2_VAL            0x603a2276
#define SPACEMIT_COMBPHY_USB_REG3                (0x02 << 2)
#define SPACEMIT_COMBPHY_USB_REG3_VAL            0x97c
#define SPACEMIT_COMBPHY_USB_REG4                (0x06 << 2)
#define SPACEMIT_COMBPHY_USB_REG4_VAL            0x0
#define SPACEMIT_COMBPHY_USB_PLL_REG             0x8
#define SPACEMIT_COMBPHY_USB_PLL_MASK            0x1
#define SPACEMIT_COMBPHY_USB_PLL_VAL             0x1
#define SPACEMIT_COMBPHY_USB_TERM_SHORT          0x3000
#define SPACEMIT_COMBPHY_USB_LFPS_THRES_DEFAULT  (0x3)

#endif
