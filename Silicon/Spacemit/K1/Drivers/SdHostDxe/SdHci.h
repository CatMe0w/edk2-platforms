/** @file
  The header file that provides definitions and function declarations
  related to the SD Host Controller Interface (SDHCI) for SD card host controllers.

  Copyright (c) 2016-2017, ARM Limited and Contributors. All rights reserved.
  Copyright (c) 2023, Academy of Intelligent Innovation, Shandong Universiy, China.P.R. All rights reserved.<BR>
  Copyright (c) 2024, Spacemit. All rights reserved.
  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef _SD_HCI_H_
#define _SD_HCI_H_

#include <Protocol/MmcHost.h>
#include <Protocol/EmbeddedGpio.h>

#define MMCHC_SIGNATURE         SIGNATURE_32 ('M', 'M', 'C', 'H')
#define MMCHC_INSTANCE_FROM_THIS(a)    CR (a, MMC_HOST_CONTROLLER_INSTANCE, MmcHost, MMCHC_SIGNATURE)

#define MMC_BLOCK_SIZE          512U

#define CMD8_SD_ARG             (0x0UL << 12 | BIT8 | 0xCEUL << 0)
#define CMD8_MMC_ARG            (0)
#define MMC_ACMD22              (MMC_INDX(22) | MMC_CMD_WAIT_RESPONSE)

#define MMC_USE_DMA             0x0
#define MMC_USE_PIO             0x1
#define MMC0_IO_BASE            (FixedPcdGet64(PcdSpacemitMmc0IOBase))
#define MMC2_IO_BASE            (FixedPcdGet64(PcdSpacemitMmc2IOBase))

/* PMUap base*/
#define K1_APMU_BASE            (FixedPcdGet64(PcdSpacemitAPMURegBase))
#define PMU_SDH0_CLK_CTRL       (K1_APMU_BASE + 0x54)
#define PMU_SDH1_CLK_CTRL       (K1_APMU_BASE + 0x58)
#define PMU_SDH2_CLK_CTRL       (K1_APMU_BASE + 0xE0)
#define PMU_SD_CLK_CTRL         (PMU_SDH0_CLK_CTRL)
#define PMU_EMMC_CLK_CTRL       (PMU_SDH2_CLK_CTRL)

#define PMU_SDH_AXI_RST         BIT0 // All SDH AXI Reset
#define PMU_SDH_RST             BIT1 // SDH Peripheral Reset
#define PMU_SDH_AXICLK_EN       BIT3 // All SDH AXI Clock Enable
#define PMU_SDH_CLK_EN          BIT4 // SDH Peripheral Clock Enable
#define PMU_SDH_CLK_FC_REQ      BIT11 // SDH Clock Frequency Change Request

#define PMU_SDH_CLK_SEL_BASE    5 // SDH Clock Select
#define PMU_SDH_CLK_DIV_BASE    8 // SDH Clock Frequency Divisor

#define SDH_CLK_SRC_0           0
#define SDH_CLK_SRC_1           1
#define SDH_CLK_SRC_2           2
#define SDH_CLK_SRC_3           3

#define SDH_CLK_SRC_0_FREQ      (409 * 1000 * 1000) // 409MHz
#define SDH_CLK_SRC_1_FREQ      (614 * 1000 * 1000) // 614MHz
#define SDH_CLK_SRC_2_FREQ      (832 * 1000 * 1000) // 832MHz
#define SDH_CLK_SRC_3_FREQ      (800 * 1000 * 1000) // 800MHz

#define SDHC_DEFAULT_CLOCK_IN   (208 * 1000 * 1000) // 208MHz
#define SDHC_DEFAULT_CLOCK_SRC  SDH_CLK_SRC_0
#define SDHC_DEFAULT_CLOCK_DIV  1

//SDCLK Frequency Select, base bus clock = 208Mhz
#define SDHC_CLOCK_FREQUENCY_MASK       (~(0x3FF << 6))
#define SDCLK_FREQUENCY_SECLECT_MAX     (0x3FF)
#define SDHC_CLOCK_FREQUENCY_100KHZ     (100 * 1000)
#define SDHC_CLOCK_FREQUENCY_200KHZ     (200 * 1000)
#define SDHC_CLOCK_FREQUENCY_100MHZ     (100 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_200MHZ     (200 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_400MHZ     (400 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_50MHZ      (50 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_25MHZ      (25 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_12_5MHZ    (12500 * 1000)
#define SDHC_CLOCK_FREQUENCY_6MHZ       (6 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_3MHZ       (3 * 1000 * 1000)

/* sd controller register definition */
#define SDHC_DMA_ADDR           (0x000)     // DMA transfer Address
#define SDHC_BLK_CRTL           (0x004)     //Block Size and Count
#define SDHC_BLOCK_SIZE         (0x004)
#define SDHC_BLOCK_COUNT        (0x006)
#define SDHC_ARG                (0x008)     //Command argument
#define SDHC_CMD_MODE           (0x00C)     //Command and transfer mode
#define SDHC_RESP0              (0x010)     //Response Register 0 and 1
#define SDHC_RESP1              (0x014)     //Response Register 2 and 3
#define SDHC_RESP2              (0x018)     //Response Register 4 and 5
#define SDHC_RESP3              (0x01C)     //Response Register 6 and 7
#define SDHC_FIFO_ADDR          (0x020)     //Buffer Data Port
#define SDHC_PRESENT_STATE      (0x024)     //Present State
#define SDHC_HOST_CRTL          (0x028)     //Host Control
#define SDHC_CLK_CRTL           (0x02C)     //Clock and Timeout Control/Software Reset
#define SDHC_NORMAL_STATE       (0x030)     //Normal and Error Status
#define SDHC_STATE_ENABLE       (0x034)     //Normal and Error Status Enable
#define SDHC_INT_ENABLE         (0x038)     //Normal and Error Interrupt Enable
#define SDHC_PHY_PADCFG         (0x178)     //PHY Pad Configuration
#define SDHC_PHY_CTRL           (0x160)     //PHY related common function/timing

#define SDHC_MAKE_CMD(c, f, m)      ((((c) & 0xff) << 24) | ((f) & 0xff0000) | ((m) & 0xffff))
#define SDHC_MAKE_BLKSZ(dma, blksz) ((((dma) & 0x7) << 12) | ((blksz) & 0xFFF))

#define SDHC_TRNS_RESP_INT              BIT8

// SDHC mode bits mask
#define SDHC_MODE_DMA_ENABLE            BIT0 // DMA enable,bit0
#define SDHC_MODE_BLKCNT_ENABLE         BIT1 // Block Count Enable,bit1
#define SDHC_MODE_AUTO12_ENABLE         BIT2
#define SDHC_MODE_AUTO23_ENABLE         BIT3
#define SDHC_MODE_DATA_READ             BIT4 // Data Transfer Direction Select,bit4
#define SDHC_MODE_MULTI_BLOCK           BIT5 // Multiple Block Select,bit5

// SDHC flag bit mask
#define SDHC_FLAG_CHECK_CRC             BIT19 // check crc error
#define SDHC_FLAG_CHECK_INDEX           BIT20 // check cmdindex error
#define SDHC_FLAG_DATA_PRESENT          BIT21 // Data present,bit5

/* Response Type */
#define SDHC_RES_TYPE_NONE              (0 << 16)
#define SDHC_RES_TYPE_136BIT            (1 << 16)
#define SDHC_RES_TYPE_48BIT             (2 << 16)
#define SDHC_RES_TYPE_48BIT_BUSY        (3 << 16)
#define SDHC_RES_TYPE                   (3 << 16)

/* Cmd Type */
#define SDHC_CMD_TYPE_NORMAL            (0 << 6)
#define SDHC_CMD_TYPE_SUSPEND           (1 << 6)
#define SDHC_CMD_TYPE_RESUME            (2 << 6)
#define SDHC_CMD_TYPE_ABORT             (3 << 6)

/* SDHC_PRESENT_STATE */
#define SDHC_PRESENT_DATA_MASK          (~(0xF << 20))
#define SDHC_PRESENT_DATA_LEVEL         (0xF << 20)
#define SDHC_PRESENT_CCMD_INHIBIT       BIT0
#define SDHC_PRESENT_DCMD_INHIBIT       BIT1
#define SDHC_PRESENT_BUF_WR_ENABLE      BIT10
#define SDHC_PRESENT_BUF_RD_ENABLE      BIT11
#define SDHC_PRESENT_CARD_INSERT        BIT16
#define SDHC_PRESENT_CARD_STABLE        BIT17
#define SDHC_PRESENT_CARD_DETECT        BIT18
#define SDHC_PRESENT_WRITE_PROTECT      BIT19
#define SDHC_PRESENT_DATA0_LEVEL        BIT20
#define SDHC_PRESENT_DATA1_LEVEL        BIT21
#define SDHC_PRESENT_DATA2_LEVEL        BIT22
#define SDHC_PRESENT_DATA3_LEVEL        BIT23
#define SDHC_PRESENT_CMD_LEVEL          BIT24

/* SDHC_HOST_CRTL */
/* bits mask */
#define SDHC_HOST_HI_SPEED_ENABLE       BIT2	//Extend Data Output Enable,bit2
#define SDHC_HOST_BUS_POWER_ENABLE      BIT8	//SDHC Bus Power,bit8

/* dma select */
#define SDHC_HOST_SELECT_DMA_MASK       (~(3<<3))
#define SDHC_HOST_SELECT_SDMA           (0<<3)
#define SDHC_HOST_SELECT_ADMA1          (1<<3)
#define SDHC_HOST_SELECT_ADMA2          (2<<3)

/* SDHC_CLK_CRTL */
/* bits mask */
#define SDHC_CLOCK_INTERNAL_ENABLE      BIT0	//0x02C,Internal Clock Enable,bit0
#define SDHC_CLOCK_INTERNAL_STABLE      BIT1	//Internal Clock Stable,bit1
#define SDHC_CLOCK_TO_CARD_ENABLE       BIT2	//SDCLK Clock to card Enable,bit2
#define SDHC_CLOCK_GENERATOR_SEL        BIT5	//Clock Generator Select,bit5
#define SDHC_CLOCK_SOFT_RESET_ALL       BIT24	//Software Reset for All,bit8
#define SDHC_CLOCK_SOFT_RESET_CMD       BIT25	//Soft Reset for Command Part of Logic,bit9
#define SDHC_CLOCK_SOFT_RESET_DATA      BIT26	//Soft Reset for Data Port of Logic,bit10

/* Timeout Value */
#define SDHC_CLOCK_TIMEOUT_MASK         (~(0xF << 16))
#define SDHC_CLOCK_DEFAULT_TIMEOUT      (0xE << 16)

/* SDHC_NORMAL_STATE,SDHC_STATE_ENABLE,SDHC_INT_ENABLE */
/* sdhc_int_state bits mask */
#define SDHC_STATE_CMD_COMPLETE         BIT0    //0x030,Command Complete,bit0
#define SDHC_STATE_XFER_COMPLETE        BIT1    //Transfer Complete,bit1
#define SDHC_STATE_BLK_GAP_EVENT        BIT2    //Block Gap Event,bit2
#define SDHC_STATE_DMA_INT              BIT3    //DMA Interrupt,bit3
#define SDHC_STATE_TX_READY             BIT4    //Tx Ready,bit4
#define SDHC_STATE_RX_READY             BIT5    //Rx Ready,bit5
#define SDHC_STATE_CARD_INSERT          BIT6    //Card Insertion Interrupt,bit6
#define SDHC_STATE_CARD_REMOVE          BIT7    //CARD_REM_INT,bit7
#define SDHC_STATE_CARD_INT             BIT8    //Card Interrupt,bit8
#define SDHC_STATE_INT_A                BIT9    //INT_A,bit9
#define SDHC_STATE_INT_B                BIT10   //INT_B,bit10
#define SDHC_STATE_INT_C                BIT11   //INT_C,bit11
#define SDHC_STATE_RETUNINIG_INT        BIT12   //Re_tuning Event,bit12
#define SDHC_STATE_ERR_INT              BIT15   //Error Interrupt,bit15
#define SDHC_STATE_CMD_TIMEOUT          BIT16   //0x032,Command Timeout Error,bit0
#define SDHC_STATE_CMD_CRCERR           BIT17   //Command CRC Error,bit1
#define SDHC_STATE_CMD_ENDERR           BIT18   //Command End Bit Error,bit2
#define SDHC_STATE_CMD_IDXERR           BIT19   //Command Index Error,bit3
#define SDHC_STATE_DATA_TIMEOUT         BIT20   //Data Timeout Error,bit4
#define SDHC_STATE_DATA_CRCERR          BIT21   //Read Data CRC Error,bit5
#define SDHC_STATE_DATA_ENDERR          BIT22   //ReadDataEnd Bit Error,bit6
#define SDHC_STATE_CURRENT_ERR          BIT23   //Current Limit Error,bit7
#define SDHC_STATE_AUTOCMD12_ERR        BIT24   //Auto CMD12 Error,bit8
#define SDHC_STATE_ADMA_ERR             BIT25   //ADMA Error,bit9
#define SDHC_STATE_SPI_ERR              BIT28   //SPI Mode Error,bit12
#define SDHC_STATE_AXI_RESP_ERR         BIT29   //AXI Bus Response Error,bit13
#define SDHC_STATE_CPL_TIMEOUT_ERR      BIT30   //Command Completion Signal Timeout Error,bit14
#define SDHC_STATE_CRC_STATUS_ERR       BIT31   //CRC Status Error,bit15


//SDCLK Frequency Select, base bus clock=200Mhz
#define SDHC_CLOCK_FREQUENCY_MASK       (~(0x3FF << 6))
#define SDCLK_FREQUENCY_SECLECT_MAX     (0x3FF)
#define SDHC_CLOCK_FREQUENCY_100KHZ     (100 * 1000)
#define SDHC_CLOCK_FREQUENCY_200KHZ     (200 * 1000)
#define SDHC_CLOCK_FREQUENCY_100MHZ     (100 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_200MHZ     (200 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_400MHZ     (400 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_50MHZ      (50 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_25MHZ      (25 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_12_5MH     (12500 * 1000)
#define SDHC_CLOCK_FREQUENCY_6MHZ       (6 * 1000 * 1000)
#define SDHC_CLOCK_FREQUENCY_3MHZ       (3 * 1000 * 1000)

/* Data Width */
#define SDHC_HOST_BUS_WIDTH_MASK        0xFFFFFFDD
#define SDHC_HOST_BUS_WIDTH_1BIT        0x00
#define SDHC_HOST_BUS_WIDTH_4BIT        0x02
#define SDHC_HOST_BUS_WIDTH_8BIT        0x20

/* SD Bus Voltage */
#define SDHC_HOST_BUS_VOLTAGE_MASK      (~(7<<9))
#define SDHC_HOST_BUS_VOLTAGE_1V8       (5<<9)
#define SDHC_HOST_BUS_VOLTAGE_3V0       (6<<9)
#define SDHC_HOST_BUS_VOLTAGE_3V3       (7<<9)

#define SDHC_LEGACY_CTRL                (0x10C) //SDHC LEGACY CTRL Parameters
#define SDHC_MMC_CTRL                   (0x114) //SDHC MMC DEVICE CTRL
#define SDHC_TX_CFG                     (0x11C) //SDHC TX Configuration

/* SDHC_LEGACY_CTRL 0x10C */
/* bits mask */
#define SDHC_LEGACY_CTRL_PIO_RDFC               BIT0    //0x10C,PIO Read FIFO Check,bit0
#define SDHC_LEGACY_CTRL_ASYNC_IO_EN            BIT1    //Async Read Interface Enable,bit1
#define SDHC_LEGACY_CTRL_INAND_SEL              BIT2    //Soft reset enable for trigger command,bit2
#define SDHC_LEGACY_CTRL_BOOT_ACK               BIT3    //Boot Ack,bit3
#define SDHC_LEGACY_CTRL_SQU_EMPTY_CHECK        BIT4    //SQU Empty Check,bit4
#define SDHC_LEGACY_CTRL_SQU_FULL_CHECK	        BIT5    //SQU Full Check,bit5
#define SDHC_LEGACY_CTRL_GEN_PAD_CLK_ON         BIT6    //Generate Pad Clock,bit6
#define SDHC_LEGACY_CTRL_SPI_ENABLE             BIT8    //Enable SPI Mode,bit8
#define SDHC_LEGACY_CTRL_SPI_ERR_TOKEN_MASK     (~(0x1F << 9))
#define SDHC_LEGACY_CTRL_SPI_ERR_TOKEN_BASE     9
#define SDHC_LEGACY_CTRL_GEN_PAD_CLK_CNT_MASK   (~(0xFF << 24))
#define SDHC_LEGACY_CTRL_GEN_PAD_CLK_CNT_BASE   24

/* SDHC_MMC_CTRL 0x114 */
/* bits mask */
#define SDHC_MMC_MISC_INT_INT_EN        BIT0    //misc_int Interrupt Enable,bit0
#define SDHC_MMC_MISC_INT_EN            BIT1    //misc_int status enable,bit1
#define SDHC_MMC_MISC_INT               BIT2    //misc_int,bit2
#define SDHC_MMC_CPL_COMPLETE_INT_EN    BIT4    //cpl_complete Interrupt Enable,bit4
#define SDHC_MMC_CPL_COMPLETE_EN        BIT5    //cpl_complete Enable,bit5
#define SDHC_MMC_CPL_COMPLETE           BIT6    //cpl_complete,bit6
#define SDHC_MMC_ENHANCE_STROBE_EN      BIT8    //MMC HS400 enhanced strobe enable,bit8
#define SDHC_MMC_MMC_HS400              BIT9    //MMC HS400 mode,bit9
#define SDHC_MMC_MMC_HS200              BIT10   //MMC HS200 mode,bit10
#define SDHC_MMC_MMC_RESETN             BIT11   //MMC Resetn,bit11
#define SDHC_MMC_TYPE_EMMC              BIT12   //MMC Card

/* SDHC_TX_CFG 0x11C */
/* bits mask */
#define SDHC_RX_CFG_TX_HOLD_DELAY0_MASK (~(0x3FF << 0))     //tx hold delay0,bit0-9
#define SDHC_RX_CFG_TX_HOLD_DELAY0_BASE 0
#define SDHC_RX_CFG_TX_HOLD_DELAY1_MASK (~(0x3FF << 16))    //tx hold delay1,bit16-25
#define SDHC_RX_CFG_TX_HOLD_DELAY1_BASE 16
#define SDHC_TX_CFG_TX_DLINE_SRC_SEL    (29)    //tx delayline clock  source selection,bit29
#define SDHC_TX_CFG_INT_CLK_SEL         BIT30   //tx internal clock selection,bit30
#define SDHC_TX_CFG_MUX_SEL             BIT31   //tx mux selection,bit31

#define SDHC_RX_BIAS_CTRL_SHIFT         5

/**
  card detect status
  -1: haven't check the card detect register
  0 : no card detected
  1 : card detected
**/
#define SDCARD_STATUS_UNKNOWN       (-1)
#define SDCARD_STATUS_INSERTED      (1)
#define SDCARD_STATUS_NOT_INSERTED  (0)

typedef enum _CARD_DETECT_STATE {
  CardDetectRequired = 0,
  CardDetectInProgress,
  CardDetectCompleted
} CARD_DETECT_STATE;

typedef struct {
  UINT32 CmdIdx;
  UINT32 CmdArg;
  UINT32 ResponseType;
  UINT32 Response[4];
} _MMC_CMD;

typedef struct {
  UINTN             RegBase;
  UINT32            ClkSource;
  UINT32            ClkRate;
  UINT32            BusWidth;
  UINT32            DetectGpio;
  UINT32            PluginState;
  UINT32            Flags;
  INT32             CardIn;
  CARD_DETECT_STATE CardDetectState;
  BOOLEAN           CardIsPresent;
  BOOLEAN           IsEmmc;
  BOOLEAN           IsMultiBlock;
} BM_MMC_PARAMS;

typedef struct {
  UINTN                 Signature;
  EFI_HANDLE            Handle;
  EFI_MMC_HOST_PROTOCOL MmcHost;
  EMBEDDED_GPIO         *Gpio;
  BM_MMC_PARAMS         BmParams;
  _MMC_CMD              PreviousCmd;
} MMC_HOST_CONTROLLER_INSTANCE;

typedef enum {
  UNKNOWN_CARD,
  MMC_CARD,              // MMC card
  MMC_CARD_HIGH,         // MMC Card with High capacity
  EMMC_CARD,             // eMMC 4.41 card
  SD_CARD,               // SD 1.1 card
  SD_CARD_2,             // SD 2.0 or above standard card
  SD_CARD_2_HIGH         // SD 2.0 or above high capacity card
} CARD_TYPE;

/**
  SD card sends command.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in]  Idx       Command ID.
  @param[in]  Arg       Command argument.

  @retval  EFI_SUCCESS             The command was sent successfully.
  @retval  EFI_DEVICE_ERROR        There was an error during the command transmission or response handling.
  @retval  EFI_TIMEOUT             The command transmission or response handling timed out.

**/
EFI_STATUS
EFIAPI
BmSdSendCmd(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN MMC_CMD                       Idx,
  IN UINT32                        Arg);

/**
  Get SD card response.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in]  RespType  Type of response data.
  @param[out] Buffer    Response data.

  @retval  EFI_SUCCESS             The command was sent successfully.
  @retval  EFI_INVALID_PARAMETER   Parameter input is invalid.

**/
EFI_STATUS
EFIAPI
BmSdReceiveResponse (
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN MMC_RESPONSE_TYPE             Type,
  IN UINT32                        *Buffer);

/**
  Detect the status of the SD card.

  @param[in]  MmcHcInstance  MMC host controller instance.

  @return The status of the SD card:
          - SDCARD_STATUS_INSERTED:      The SD card is inserted.
          - SDCARD_STATUS_NOT_INSERTED:  The SD card is not inserted.
          - SDCARD_STATUS_UNKNOWN:       The status of the SD card is unknown.

**/
INT32
BmSdCardDetect(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance);

/**
  Set the input/output settings for the SD card.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in] Clk     The clock frequency for the SD card.
  @param[in] Width   The bus width for data transfer.
  @param[in] TimingMode     Timing mode, HS200, HS400...

  @retval EFI_SUCCESS             The input/output settings were set successfully.
  @retval EFI_UNSUPPORTED         The specified bus width is not supported.

**/
EFI_STATUS
BmSdSetIos(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN UINT32                        Clk,
  IN UINT32                        Width,
  IN UINT32                        TimingMode);

/**
  Prepare the SD card for data transfer.
  Set the number and size of data blocks before sending IO commands to the SD card.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in]  Lba       Logical Block Address.
  @param[in]  Buf       Buffer Address.
  @param[in]  Size      Size of Data Blocks.

  @retval EFI_SUCCESS             The SD card was prepared successfully.
  @retval Other                   An error occurred during the preparation of the SD card.

**/
EFI_STATUS
BmSdPrepare(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN INT32                         Lba,
  IN UINTN                         Buf,
  IN UINTN                         Size);

/**
  SD card sends command to read data blocks.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in]  Lba       Logical Block Address.
  @param[in]  Buf       Buffer Address.
  @param[in]  Size      Size of Data Blocks.

  @retval  EFI_SUCCESS             The command to read data blocks was sent successfully.
  @retval  EFI_TIMEOUT             The command transmission or data transfer timed out.

**/
EFI_STATUS
BmSdRead(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN INT32                         Lba,
  IN UINT32                        *Buf,
  IN UINTN                         Size);

/**
  SD card sends commands to write data blocks.

  @param[in]  MmcHcInstance  MMC host controller instance.
  @param[in]  Lba       Logical Block Address.
  @param[in]  Buf       Buffer Address.
  @param[in]  Size      Size of Data Blocks.

  @retval  EFI_SUCCESS             The command to write data blocks was sent successfully.
  @retval  EFI_TIMEOUT             The command transmission or data transfer timed out.

**/
EFI_STATUS
BmSdWrite(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance,
  IN INT32                         Lba,
  IN UINT32                        *Buf,
  IN UINTN                         Size);

/**
  Initialize the SD card.

  This function performs the initialization of the SD card hardware and settings.

  @param[in]  MmcHcInstance  MMC host controller instance.

  @retval EFI_SUCCESS  The SD card was initialized successfully.

**/
EFI_STATUS
SdInit(
  IN MMC_HOST_CONTROLLER_INSTANCE  *MmcHcInstance);

#endif
