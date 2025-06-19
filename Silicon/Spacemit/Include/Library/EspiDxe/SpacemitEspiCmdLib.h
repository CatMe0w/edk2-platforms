/** @file
  eSPI Master Controller head file.

  @copyright
  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.<BR>
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#ifndef __SPACEMIT_ESPI_CMD_LIB_
#define __SPACEMIT_ESPI_CMD_LIB_

#include <Uefi.h>
#include <Library/IoLib.h>

#define REG_2BIT_MASK                         0x003
#define REG_3BIT_MASK                         0x007
#define REG_4BIT_MASK                         0x00F
#define REG_6BIT_MASK                         0x03F
#define REG_8BIT_MASK                         0x0FF
#define REG_16BIT_MASK                        0xFFFF
#define MAKEWORD(L,H)                         ((UINT16)(((UINT16)(L))|((UINT16)(H)) << 8))
#define MAKELONG(L,H)                         ((UINT32)(((UINT32)(L))|((UINT32)(H)) << 16))
#define _GET_FVn(N, NAME, VALUE)    \
    (((VALUE) >> (NAME##_OFFSET(N))) & (NAME##_MASK))
#define _SET_FVn(N, NAME, VALUE)    \
    (((VALUE) & (NAME##_MASK)) << (NAME##_OFFSET(N)))

#define _SET_FV(NAME, VALUE)                  \
    (((unsigned long)(0) + ((VALUE) & (NAME##_MASK))) << (NAME##_OFFSET))
#define _GET_FV(NAME, VALUE)                  \
    (((unsigned long)(0) + ((VALUE) >> (NAME##_OFFSET))) & (NAME##_MASK))

#define REG32_8BIT_INDEX(N)                   ((((UINT32)(N)) & (~(unsigned long)(3))) >> 2)
#define REG32_8BIT_OFFSET(N)                  ((((UINT32)(N)) & (unsigned long)(3)) << 3)
/* DN_TXHDR_0
 * DN_TXHDR_1
 * DN_TXHDR_2
 */
#define ESPI_DNCMD_HDATA_OFFSET(N)            REG32_8BIT_OFFSET((N) + 1)
#define ESPI_DNCMD_HDATA_MASK                 REG_8BIT_MASK
#define ESPI_DNCMD_HDATA(N, VALUE)            _SET_FVn(N, ESPI_DNCMD_HDATA, VALUE)
#define ESPI_DNCMD_GET_HDATA(N, VALUE)        _GET_FVn(N, ESPI_DNCMD_HDATA, VALUE)

#define ESPI_DNCMD_SLAVE_SEL_OFFSET           4
#define ESPI_DNCMD_SLAVE_SEL_MASK             REG_2BIT_MASK
#define ESPI_DNCMD_SLAVE_SEL(VALUE)           _SET_FV(ESPI_DNCMD_SLAVE_SEL, VALUE)
#define ESPI_DNCMD_EN                         BIT3
#define ESPI_DNCMD_TYPE_OFFSET                0
#define ESPI_DNCMD_TYPE_MASK                  REG_3BIT_MASK
#define ESPI_DNCMD_TYPE(VALUE)                _SET_FV(ESPI_DNCMD_TYPE, VALUE)


/* Register Offset */
#define ESPI_DN_TXHDR                       (0x00)
#define ESPI_DN_TXHDRN(N)                   (0x00 + (REG32_8BIT_INDEX((N) + 1) << 2))
#define ESPI_DN_TXDATA_PORT                 (0x0C)
#define ESPI_UP_RXHDR                       (0x10)
#define ESPI_UP_RXHDRN(N)                   (0x10 + (REG32_8BIT_INDEX((N) + 1) << 2))
#define ESPI_UP_RXDATA_PORT                 (0x18)
#define ESPI_MASTER_CAP                     (0x2C)
#define ESPI_GLOBAL_CONTROL_0               (0x30)
#define ESPI_GLOBAL_CONTROL_1               (0x34)
#define ESPI_PR_BASE_ADDR_MEM0              (0x38)
#define ESPI_PR_BASE_ADDR_MEM1              (0x3C)
#define ESPI_SLAVE0_STS_SHADOW              (0x44)
#define ESPI_SLAVE0_CONFIG                  (0x68)
#define ESPI_SLAVE0_INT_EN                  (0x6C)
#define ESPI_SLAVE0_INT_STS                 (0x70)
#define ESPI_SLAVE0_RXMSG_HDR0              (0x74)
#define ESPI_SLAVE0_RXMSG_HDR1              (0x78)
#define ESPI_SLAVE0_RXMSG_DATA_PORT         (0x7C)
#define ESPI_SLAVE0_RXVW_STS                (0x98)
#define ESPI_SLAVE0_RXVW                    (0x9C)
#define ESPI_SLAVE0_RXVW_DATA               (0xA0)
#define ESPI_SLAVE0_RXVW_INDEX              (0xA4)
#define ESPI_SLAVE0_VW_CTL                  (0xA8)
#define ESPI_SLAVE0_VW_POLARITY             (0xAC)



/* 4.2 Command phase */
#define ESPI_CMD_PUT_PC                     0x00
#define ESPI_CMD_GET_PC                     0x01
#define ESPI_CMD_PUT_NP                     0x02
#define ESPI_CMD_GET_NP                     0x03
#define ESPI_CMD_PUT_IORD_SHORT(C)          (0x40 | (C))
#define ESPI_CMD_PUT_IOWR_SHORT(C)          (0x44 | (C))
#define ESPI_CMD_PUT_MEMRD32_SHORT(C)       (0x48 | (C))
#define ESPI_CMD_PUT_MEMWR32_SHORT(C)       (0x4C | (C))
#define ESPI_CMD_PUT_VWIRE                  0x04
#define ESPI_CMD_GET_VWIRE                  0x05
#define ESPI_CMD_PUT_OOB                    0x06
#define ESPI_CMD_GET_OOB                    0x07
#define ESPI_CMD_PUT_FLASH_C                0x08
#define ESPI_CMD_GET_FLASH_NP               0x09
#define ESPI_CMD_GET_STATUS                 0x25
#define ESPI_CMD_SET_CONFIGURATION          0x22
#define ESPI_CMD_GET_CONFIGURATION          0x21
#define ESPI_CMD_RESET                      0xFF

/* 5.5.1 Cycle Types */
#define ESPI_TAG_OFFSET                     4
#define ESPI_TAG_MASK                       REG_4BIT_MASK
#define ESPI_TXHDR_TAG(VALUE)               _SET_FV(ESPI_TAG, VALUE)
#define ESPI_RXHDR_TAG(VALUE)               _GET_FV(ESPI_TAG, VALUE)
#define ESPI_LEN_OFFSET                     0
#define ESPI_LEN_MASK                       REG_4BIT_MASK
#define ESPI_TXHDR_LEN(VALUE)               _SET_FV(ESPI_LEN, VALUE)
#define ESPI_RXHDR_LEN(VALUE)               _GET_FV(ESPI_LEN, VALUE)
#define ESPI_TXHDR_LENGTH(HEADER, LEN)                           \
    do {                                                         \
        HEADER[1] &= ~ESPI_TXHDR_LEN(REG_4BIT_MASK);             \
        HEADER[1] |= ESPI_TXHDR_LEN((UINT8)((LEN) >> 8));        \
        HEADER[2] = ((UINT8)(LEN));                              \
    } while (0)
#define ESPI_RXHDR_LENGTH(HEADER)                                \
    MAKEWORD(HEADER[2], ESPI_RXHDR_LEN(HEADER[1]))


/* SLAVE0_CONFIG */
#define ESPI_CRC_CHECK_EN                     BIT31

#define ESPI_ESPI_RSTN                        BIT5
#define ESPI_SW_RST                           BIT0

/*7.2.1.3 General Capabilities and Configurations    */
#define ESPI_SLAVE_GEN_CFG                    0x08
#define ESPI_GEN_CRC_ENABLE                   BIT31
#define ESPI_ALERT_MODE_SEL                   BIT30
#define ESPI_GEN_ALERT_MODE_PIN               BIT28
#define ESPI_GEN_OPEN_DRAIN_ALERT_SEL         BIT23
#define ESPI_GEN_OPEN_DRAIN_ALERT_SUP         BIT19
#define ESPI_GEN_FLASH_CHAN_SUP               BIT3
#define ESPI_GEN_OOB_CHAN_SUP                 BIT2
#define ESPI_GEN_VWIRE_CHAN_SUP               BIT1
#define ESPI_GEN_PERI_CHAN_SUP                BIT0

#define ESPI_SLAVE_PERI_CFG                   0x10

#define ESPI_SLAVE_VWIRE_CFG                  0x20

#define ESPI_SLAVE_OOB_CFG                    0x30

#define ESPI_SLAVE_FLASH_CFG                  0x40
#define ESPI_GEN_IO_MODE_SEL_OFFSET           26
#define ESPI_GEN_IO_MODE_SEL_MASK             REG_2BIT_MASK
#define ESPI_GEN_IO_MODE_SEL(VALUE)           _GET_FV(ESPI_GEN_IO_MODE_SEL, VALUE)
#define ESPI_IO_MODE_SEL_OFFSET               28
#define ESPI_IO_MODE_SEL_MASK                  REG_2BIT_MASK
#define ESPI_IO_MODE_SEL(MODE)                _SET_FV(ESPI_IO_MODE_SEL, MODE)
#define ESPI_CLK_FREQ_SEL_OFFSET              25
#define ESPI_CLK_FREQ_SEL_MASK                REG_3BIT_MASK
#define ESPI_CLK_FREQ_SEL(FREQ)               _SET_FV(ESPI_CLK_FREQ_SEL, FREQ)
#define ESPI_GEN_OP_FREQ_SEL_OFFSET           20
#define ESPI_GEN_OP_FREQ_SEL_MASK             REG_3BIT_MASK
#define ESPI_GEN_OP_FREQ_SEL(VALUE)           _GET_FV(ESPI_GEN_OP_FREQ_SEL, VALUE)
#define ESPI_GEN_IO_MODE_SUP_OFFSET           24
#define ESPI_GEN_IO_MODE_SUP_MASK             REG_2BIT_MASK
#define ESPI_GEN_IO_MODE_SUP(VALUE)           _GET_FV(ESPI_GEN_IO_MODE_SUP, VALUE)
#define ESPI_GEN_OP_FREQ_SUP_OFFSET           16
#define ESPI_GEN_OP_FREQ_SUP_MASK             REG_3BIT_MASK
#define ESPI_GEN_OP_FREQ_SUP(VALUE)           _GET_FV(ESPI_GEN_OP_FREQ_SUP, VALUE)
#define ESPI_GEN_ALERT_MODE_IO1               0
#define ESPI_GEN_ALERT_TYPE_OD               ESPI_GEN_OPEN_DRAIN_ALERT_SEL
#define ESPI_GEN_OP_FREQ_20MHZ               0
#define ESPI_GEN_OP_FREQ_25MHZ               1
#define ESPI_GEN_OP_FREQ_33MHZ               2
#define ESPI_GEN_OP_FREQ_50MHZ               3
#define ESPI_GEN_OP_FREQ_66MHZ               4
#define ESPI_GEN_IO_MODE_SINGLE              0x0
#define ESPI_GEN_IO_MODE_DUAL                0x1
#define ESPI_GEN_IO_MODE_QUAD                0x2
#define ESPI_GEN_CAP_MASK                        \
    (ESPI_GEN_IO_MODE_SUP(ESPI_GEN_IO_MODE_SUP_MASK) |    \
     ESPI_GEN_OPEN_DRAIN_ALERT_SUP |                      \
     ESPI_GEN_OP_FREQ_SUP(ESPI_GEN_OP_FREQ_SUP_MASK) |    \
     ESPI_GEN_FLASH_CHAN_SUP |                            \
     ESPI_GEN_OOB_CHAN_SUP |                              \
     ESPI_GEN_VWIRE_CHAN_SUP |                            \
     ESPI_GEN_PERI_CHAN_SUP)


#define ESPI_PR_CHANNEL_ENABLE                 BIT3
#define ESPI_VW_CHANNEL_ENABLE                 BIT2
#define ESPI_OOB_CHANNEL_ENABLE                BIT1
#define ESPI_FLASH_CHANNEL_ENABLE              BIT0


/* DN_TXHDR_0 */
#define ESPI_DNCMD_SET_CONFIGURATION                0x00
#define ESPI_DNCMD_GET_CONFIGURATION                0x01
#define ESPI_DNCMD_IN_BAND_RESET                    0x02
#define ESPI_DNCMD_PUT_VW                           0x05
#define ESPI_DNCMD_PUT_OOB                          0x06
#define ESPI_DNCMD_PUT_FLASH_C                      0x07
#define ESPI_ENABLE_PR_CHANNEL                      0x1115
#define ESPI_ENABLE_VW_CHANNEL                      0x70701
#define ESPI_ENABLE_OOB_CHANNEL                     0x111
#define ESPI_ENABLE_FLASH_CHANNEL                   0x11125

/* UP_RXHDR_0
 * UP_RXHDR_1
 */
#define ESPI_UPCMD_HDATA_OFFSET(N)                    REG32_8BIT_OFFSET((N) + 1)
#define ESPI_UPCMD_HDATA_MASK                         REG_8BIT_MASK
#define ESPI_UPCMD_HDATA(N, VALUE)                    _GET_FVn(N, ESPI_UPCMD_HDATA, VALUE)


#define CONFIG_ESPI_ALERT_IO1
#define CONFIG_ESPI_FREQ_20MHZ
#define CONFIG_ESPI_IO_SINGLE

#ifdef CONFIG_ESPI_CRC
#define ESPI_CRC_CHECKING                            ESPI_GEN_CRC_ENABLE
#else
#define ESPI_CRC_CHECKING                            0
#endif
#ifdef CONFIG_ESPI_RSP_MOD
#define ESPI_RSP_MODIFIER                            ESPI_GEN_RESP_MOD_ENABLE
#else
#define ESPI_RSP_MODIFIER                            0
#endif
#ifdef CONFIG_ESPI_ALERT_IO1
#define ESPI_ALERT_PIN                              ESPI_GEN_ALERT_MODE_IO1
#define ESPI_ALERT_TYPE                             0
#endif
#ifdef CONFIG_ESPI_ALERT_PP
#define ESPI_ALERT_PIN                              ESPI_GEN_ALERT_MODE_PIN
#define ESPI_ALERT_TYPE                             0
#endif
#ifdef CONFIG_ESPI_ALERT_OD
#define ESPI_ALERT_PIN                              ESPI_GEN_ALERT_MODE_PIN
#define ESPI_ALERT_TYPE                             ESPI_GEN_ALERT_TYPE_OD
#endif
#ifdef CONFIG_ESPI_FREQ_66MHZ
#define ESPI_OP_FREQ                                ESPI_GEN_OP_FREQ_66MHZ
#endif
#ifdef CONFIG_ESPI_FREQ_50MHZ
#define ESPI_OP_FREQ                                ESPI_GEN_OP_FREQ_50MHZ
#endif
#ifdef CONFIG_ESPI_FREQ_33MHZ
#define ESPI_OP_FREQ                                ESPI_GEN_OP_FREQ_33MHZ
#endif
#ifdef CONFIG_ESPI_FREQ_25MHZ
#define ESPI_OP_FREQ                                ESPI_GEN_OP_FREQ_25MHZ
#endif
#ifdef CONFIG_ESPI_FREQ_20MHZ
#define ESPI_OP_FREQ                                ESPI_GEN_OP_FREQ_20MHZ
#endif
#ifdef CONFIG_ESPI_IO_SINGLE
#define ESPI_IO_MODE                ESPI_GEN_IO_MODE_SINGLE
#endif
#ifdef CONFIG_ESPI_IO_DUAL
#define ESPI_IO_MODE                ESPI_GEN_IO_MODE_DUAL
#endif
#ifdef CONFIG_ESPI_IO_QUAD
#define ESPI_IO_MODE                ESPI_GEN_IO_MODE_QUAD
#endif

#define ESPI_SLAVE_IO_MODE_SUP_QUAD(CAPS)            \
    (ESPI_GEN_IO_MODE_SUP(CAPS) == ESPI_GEN_IO_MODE_QUAD)
#define ESPI_SLAVE_IO_MODE_SUP_DUAL(CAPS)            \
    (ESPI_GEN_IO_MODE_SUP(CAPS) == ESPI_GEN_IO_MODE_DUAL)
#define ESPI_SLAVE_FREQ_SUP_66MHZ(CAPS)              \
    (ESPI_GEN_OP_FREQ_SUP(CAPS) == ESPI_GEN_OP_FREQ_66MHZ)
#define ESPI_SLAVE_OP_FREQ_SUP_50MHZ(CAPS)            \
    (ESPI_GEN_OP_FREQ_SUP(CAPS) == ESPI_GEN_OP_FREQ_50MHZ)
#define ESPI_SLAVE_OP_FREQ_SUP_33MHZ(CAPS)            \
    (ESPI_GEN_OP_FREQ_SUP(CAPS) == ESPI_GEN_OP_FREQ_33MHZ)
#define ESPI_SLAVE_OP_FREQ_SUP_25MHZ(CAPS)            \
    (ESPI_GEN_OP_FREQ_SUP(CAPS) == ESPI_GEN_OP_FREQ_25MHZ)
#define ESPI_SLAVE_OP_FREQ_SUP_20MHZ(CAPS)            \
    (ESPI_GEN_OP_FREQ_SUP(CAPS) == ESPI_GEN_OP_FREQ_20MHZ)
#define ESPI_SLAVE_OP_FREQ_SUP_MAX(CAPS)            \
    (ESPI_SLAVE_FREQ_SUP_66MHZ(CAPS) ? 66 :         \
     ESPI_SLAVE_OP_FREQ_SUP_50MHZ(CAPS) ? 50 :      \
     ESPI_SLAVE_OP_FREQ_SUP_33MHZ(CAPS) ? 33 :      \
     ESPI_SLAVE_OP_FREQ_SUP_25MHZ(CAPS) ? 25 : 20)


/*SLAVE0_INT_STS*/
#define ESPI_FLASH_REQ_INT                             BIT31
#define ESPI_RXOOB_INT                                 BIT30
#define ESPI_RXMSG_INT                                 BIT29
#define ESPI_DNCMD_INT                                 BIT28
#define ESPI_RXVW_GRP3_INT                             BIT27
#define ESPI_RXVW_GRP2_INT                             BIT26
#define ESPI_RXVW_GRP1_INT                             BIT25
#define ESPI_RXVW_GRP0_INT                             BIT24
#define ESPI_CALLBACK_INT                        \
         (ESPI_FLASH_REQ_INT |                   \
          ESPI_RXOOB_INT |                       \
          ESPI_RXMSG_INT |                       \
          ESPI_DNCMD_INT |                       \
          ESPI_RXVW_GRP3_INT |                   \
          ESPI_RXVW_GRP2_INT |                   \
          ESPI_RXVW_GRP1_INT |                   \
          ESPI_RXVW_GRP0_INT)

#define ESPI_PROTOCOL_ERR_INT                    BIT15
#define ESPI_RXFLASH_OFLOW_INT                   BIT14
#define ESPI_RXMSG_OFLOW_INT                     BIT13
#define ESPI_RXOOB_OFLOW_INT                     BIT12
#define ESPI_ILLEGAL_LEN_INT                     BIT11
#define ESPI_ILLEGAL_TAG_INT                     BIT10
#define ESPI_UNSUCSS_CPL_INT                     BIT9
#define ESPI_INVALID_CT_RSP_INT                  BIT8
#define ESPI_UNKNOWN_RSP_INT                     BIT7
#define ESPI_CRC_ERR_INT                         BIT2
#define ESPI_WAIT_TIMEOUT_INT                    BIT1
#define ESPI_BUS_ERR_INT                         BIT0
#define ESPI_PROTOCOL_INT                        \
         (ESPI_PROTOCOL_ERR_INT |                \
          ESPI_RXFLASH_OFLOW_INT |               \
          ESPI_RXMSG_OFLOW_INT |                 \
          ESPI_RXOOB_OFLOW_INT |                 \
          ESPI_ILLEGAL_LEN_INT |                 \
          ESPI_ILLEGAL_TAG_INT |                 \
          ESPI_UNSUCSS_CPL_INT |                 \
          ESPI_INVALID_CT_RSP_INT |              \
          ESPI_UNKNOWN_RSP_INT |                 \
          ESPI_CRC_ERR_INT |                     \
          ESPI_WAIT_TIMEOUT_INT |                \
          ESPI_BUS_ERR_INT)

#define ESPI_NON_FATAL_INT                       BIT6
#define ESPI_FATAL_ERR_INT                       BIT5
#define ESPI_NO_RSP_INT                          BIT4
#define ESPI_RESPONSE_INT                        \
        (ESPI_NON_FATAL_INT |                    \
         ESPI_FATAL_ERR_INT |                    \
         ESPI_NO_RSP_INT)
#define ESPI_ALL_INT                             \
         (ESPI_CALLBACK_INT |                    \
          ESPI_PROTOCOL_INT |                    \
          ESPI_RESPONSE_INT)



#define ESPI_CYCLE_TYPE_OOB_MESSAGE             0x21
#define ESPI_OOB_MESSAGE_HDR_LEN                3

#define ESPI_MST_STOP_EN                         BIT3
#define ESPI_CONTROL_WATCHDOG_EN                 BIT0
#define ESPI_CONTROL_WATCHDOG_CNT_OFFSET         8
#define ESPI_CONTROL_WATCHDOG_CNT_MASK           REG_16BIT_MASK
#define ESPI_CONTROL_WATCHDOG_CNT(VALUE)         _SET_FV(ESPI_CONTROL_WATCHDOG_CNT,VALUE);
#define ESPI_CONTROL_WATCHDOG_IDEL_CNT_OFFSET    4
#define ESPI_CONTROL_WATCHDOG_IDEL_CNT_MASK      REG_3BIT_MASK
#define ESPI_CONTROL_WATCHDOG_IDEL_CNT(VALUE)    _SET_FV(ESPI_CONTROL_WATCHDOG_IDEL_CNT,VALUE);
#define ESPI_CONTROL_WATCHDOG_WAIT_CNT_OFFSET    24
#define ESPI_CONTROL_WATCHDOG_WAIT_CNT_MASK      REG_6BIT_MASK
#define ESPI_CONTROL_WATCHDOG_WAIT_CNT(VALUE)    _SET_FV(ESPI_CONTROL_WATCHDOG_WAIT_CNT,VALUE);


#define ESPI_SYSTEM_EVENT_STATUS                 BIT29
#define ESPI_SUSPEND_WARN_ACK                    BIT0

typedef struct _EFI_ESPI_PROTOCOL                EFI_ESPI_PROTOCOL;

#define SPACEMIT_ESPI_SIGNATURE                  SIGNATURE_32 ('E', 'S', 'P', 'I')
#define SPACEMIT_ESPI_FROM_THIS(a)               CR ((a), ESPI_PRIVATE_DATA, \
                                                 Espi, SPACEMIT_ESPI_SIGNATURE)

typedef
UINT8
(EFIAPI *ESPI_IO_READ) (
  IN EFI_ESPI_PROTOCOL *This,
  IN UINTN Addr
);

typedef
UINT8
(EFIAPI *ESPI_MEM_READ) (
  IN EFI_ESPI_PROTOCOL *This,
  IN UINTN Addr
);

typedef
EFI_STATUS
(EFIAPI *ESPI_IO_WRITE) (
  IN EFI_ESPI_PROTOCOL *This,
  IN UINTN Addr,
  IN UINT8 Data
);

typedef
EFI_STATUS
(EFIAPI *ESPI_MEM_WRITE) (
  IN EFI_ESPI_PROTOCOL *This,
  IN UINTN Addr,
  IN UINT8 Data
);

struct _EFI_ESPI_PROTOCOL {
  UINT64             Revision;
  ESPI_IO_READ        EspiIoRead8;
  ESPI_IO_WRITE       EspiIoWrite8;
  ESPI_MEM_READ       EspiMmioRead8;
  ESPI_MEM_WRITE      EspiMmioWrite8;
};

typedef struct {
  UINTN                   Signature;
  EFI_PHYSICAL_ADDRESS    EspiCfgBase;
  EFI_PHYSICAL_ADDRESS    EspiIoBase;
  EFI_PHYSICAL_ADDRESS    EspiMemBase;
  EFI_ESPI_PROTOCOL       Espi;
} ESPI_PRIVATE_DATA;

#endif  //__SPACEMIT_ESPI_CMD_LIB_