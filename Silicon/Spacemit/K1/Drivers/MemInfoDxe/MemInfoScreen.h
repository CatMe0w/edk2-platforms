/** @file

  Copyright (c) 2020 - 2021, Ampere Computing LLC. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef MEM_INFO_SCREEN_H_
#define MEM_INFO_SCREEN_H_

#include <Uefi.h>

#include <Library/DebugLib.h>
#include <Protocol/HiiConfigAccess.h>
#include <Protocol/HiiConfigKeyword.h>
#include <Protocol/HiiConfigRouting.h>
#include <Protocol/HiiDatabase.h>
#include <Protocol/HiiString.h>
#include <Protocol/PlatformInfo.h>

#include "MemInfoScreenNVDataStruct.h"

//
// Max support DDR capacity in K1
//
#define PLATFORM_DDR_MAX_CAPACITY  (16ULL * 1024 * 1024 * 1024)        // 16GB

//
// DDR default configuration
//
#define PLATFORM_MEMORY_DEFAUL_TYPE   "LPDDR4x"
#define PLATFORM_DDR_DEFAUL_CSNUM     (2)
#define PLATFORM_DDR_DEFAUL_DATARATE  (2400)
#define PLATFORM_DDR_DEFAUL_TXODT     (80)

//
// This is the generated IFR binary data for each formset defined in VFR.
// This data array is ready to be used as input of HiiAddPackages() to
// create a packagelist (which contains Form packages, String packages, etc).
//
extern UINT8 MemInfoScreenVfrBin[];

//
// This is the generated String package data for all .UNI files.
// This data array is ready to be used as input of HiiAddPackages() to
// create a packagelist (which contains Form packages, String packages, etc).
//
extern UINT8 MemInfoDxeStrings[];

#define MEM_INFO_DDR_SPEED_SEL_OFFSET                     OFFSET_OF (MEM_INFO_VARSTORE_DATA, DDRSpeedSel)

#define MEM_INFO_SCREEN_PRIVATE_DATA_SIGNATURE            SIGNATURE_32 ('M', 'E', 'M', 'i')

#define MEM_INFO_DDR_SPEED_SEL_QUESTION_ID                0x8001

typedef struct {
  UINTN Signature;

  EFI_HANDLE             DriverHandle;
  EFI_HII_HANDLE         HiiHandle;
  MEM_INFO_VARSTORE_DATA VarStoreConfig;

  //
  // Consumed protocol
  //
  EFI_HII_DATABASE_PROTOCOL           *HiiDatabase;
  EFI_HII_STRING_PROTOCOL             *HiiString;
  EFI_HII_CONFIG_ROUTING_PROTOCOL     *HiiConfigRouting;
  EFI_CONFIG_KEYWORD_HANDLER_PROTOCOL *HiiKeywordHandler;
  EFI_FORM_BROWSER2_PROTOCOL          *FormBrowser2;
  PLATFORM_INFO_PROTOCOL              *PlatformInfoProtocol;

  //
  // Produced protocol
  //
  EFI_HII_CONFIG_ACCESS_PROTOCOL ConfigAccess;
} MEM_INFO_SCREEN_PRIVATE_DATA;

#define MEM_INFO_SCREEN_PRIVATE_FROM_THIS(a)  CR (a, MEM_INFO_SCREEN_PRIVATE_DATA, ConfigAccess, MEM_INFO_SCREEN_PRIVATE_DATA_SIGNATURE)
#define MEM_INFO_SCREEN_PRIVATE_FROM_VARSTORECONFIG(a)  CR (a, MEM_INFO_SCREEN_PRIVATE_DATA, VarStoreConfig, MEM_INFO_SCREEN_PRIVATE_DATA_SIGNATURE)

#pragma pack(1)

///
/// HII specific Vendor Device Path definition.
///
typedef struct {
  VENDOR_DEVICE_PATH       VendorDevicePath;
  EFI_DEVICE_PATH_PROTOCOL End;
} HII_VENDOR_DEVICE_PATH;

#pragma pack()

EFI_STATUS
MemInfoScreenInitialize (
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  );

EFI_STATUS
MemInfoScreenUnload (
  IN EFI_HANDLE ImageHandle
  );

EFI_STATUS
MemInfoNvparamGet (
  OUT MEM_INFO_VARSTORE_DATA *VarStoreConfig
  );

EFI_STATUS
MemInfoNvparamSet (
  IN MEM_INFO_VARSTORE_DATA *VarStoreConfig
  );

#endif /* MEM_INFO_SCREEN_H_ */
