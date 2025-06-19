/** @file

  Copyright (c) 2020 - 2021, Ampere Computing LLC. All rights reserved.<BR>
  Copyright (c) 2025, Spacemit Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#include <Guid/MdeModuleHii.h>
#include <Library/BaseLib.h>
#include <Library/DevicePathLib.h>
#include <Library/HiiLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>

#include "MemInfoScreen.h"

#define MAX_STRING_SIZE  64
#define GB_SCALE_FACTOR  (1024*1024*1024)
#define MB_SCALE_FACTOR  (1024*1024)

EFI_GUID  gMemInfoFormSetGuid = MEM_INFO_FORM_SET_GUID;

HII_VENDOR_DEVICE_PATH  mHiiVendorDevicePath = {
  {
    {
      HARDWARE_DEVICE_PATH,
      HW_VENDOR_DP,
      {
        (UINT8)(sizeof (VENDOR_DEVICE_PATH)),
        (UINT8)((sizeof (VENDOR_DEVICE_PATH)) >> 8)
      }
    },
    MEM_INFO_FORM_SET_GUID
  },
  {
    END_DEVICE_PATH_TYPE,
    END_ENTIRE_DEVICE_PATH_SUBTYPE,
    {
      (UINT8)(END_DEVICE_PATH_LENGTH),
      (UINT8)((END_DEVICE_PATH_LENGTH) >> 8)
    }
  }
};

EFI_HANDLE                    DriverHandle  = NULL;
MEM_INFO_SCREEN_PRIVATE_DATA  *mPrivateData = NULL;

STATIC
EFI_STATUS
SetDdrDatarate (
  IN PLATFORM_INFO_PROTOCOL  *This,
  IN UINT32                  DdrDatarate
  )
{
  // Change DDR speed
  return This->SetPlatformInfo (
                                This,
                                "ddr_datarate",
                                (void *)(UINTN)DdrDatarate,
                                sizeof (UINTN)
                                );
}

/**
  This function allows a caller to extract the current configuration for one
  or more named elements from the target driver.
  @param  This                   Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param  Request                A null-terminated Unicode string in
                                 <ConfigRequest> format.
  @param  Progress               On return, points to a character in the Request
                                 string. Points to the string's null terminator if
                                 request was successful. Points to the most recent
                                 '&' before the first failing name/value pair (or
                                 the beginning of the string if the failure is in
                                 the first name/value pair) if the request was not
                                 successful.
  @param  Results                A null-terminated Unicode string in
                                 <ConfigAltResp> format which has all values filled
                                 in for the names in the Request string. String to
                                 be allocated by the called function.
  @retval EFI_SUCCESS            The Results is filled with the requested values.
  @retval EFI_INVALID_PARAMETER  Request is illegal syntax, or unknown name.
  @retval EFI_NOT_FOUND          Routing data doesn't match any storage in this
                                 driver.
**/
EFI_STATUS
EFIAPI
ExtractConfig (
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN CONST EFI_STRING                      Request,
  OUT      EFI_STRING                      *Progress,
  OUT      EFI_STRING                      *Results
  )
{
  EFI_STATUS                       Status;
  UINTN                            BufferSize;
  MEM_INFO_SCREEN_PRIVATE_DATA     *PrivateData;
  EFI_HII_CONFIG_ROUTING_PROTOCOL  *HiiConfigRouting;
  EFI_STRING                       ConfigRequest;
  EFI_STRING                       ConfigRequestHdr;
  UINTN                            Size;
  CHAR16                           *StrPointer;
  BOOLEAN                          AllocatedRequest;

  if ((Progress == NULL) || (Results == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  //
  // Initialize the local variables.
  //
  ConfigRequestHdr = NULL;
  ConfigRequest    = NULL;
  Size             = 0;
  *Progress        = Request;
  AllocatedRequest = FALSE;

  PrivateData      = MEM_INFO_SCREEN_PRIVATE_FROM_THIS (This);
  HiiConfigRouting = PrivateData->HiiConfigRouting;

  //
  // Get Buffer Storage data from EFI variable.
  // Try to get the current setting from variable.
  //
  BufferSize = sizeof (MEM_INFO_VARSTORE_DATA);
  Status     = MemInfoNvparamGet (&PrivateData->VarStoreConfig);
  if (EFI_ERROR (Status)) {
    return EFI_NOT_FOUND;
  }

  if (Request == NULL) {
    //
    // Request is set to NULL, construct full request string.
    //

    //
    // Allocate and fill a buffer large enough to hold the <ConfigHdr> template
    // followed by "&OFFSET=0&WIDTH=WWWWWWWWWWWWWWWW" followed by a Null-terminator
    //
    ConfigRequestHdr = HiiConstructConfigHdr (&gMemInfoFormSetGuid, MEM_INFO_VARSTORE_NAME, PrivateData->DriverHandle);
    Size             = (StrLen (ConfigRequestHdr) + 32 + 1) * sizeof (CHAR16);
    ConfigRequest    = AllocateZeroPool (Size);
    ASSERT (ConfigRequest != NULL);
    AllocatedRequest = TRUE;
    UnicodeSPrint (ConfigRequest, Size, L"%s&OFFSET=0&WIDTH=%016LX", ConfigRequestHdr, (UINT64)BufferSize);
    FreePool (ConfigRequestHdr);
    ConfigRequestHdr = NULL;
  } else {
    //
    // Check routing data in <ConfigHdr>.
    // Note: if only one Storage is used, then this checking could be skipped.
    //
    if (!HiiIsConfigHdrMatch (Request, &gMemInfoFormSetGuid, NULL)) {
      return EFI_NOT_FOUND;
    }

    //
    // Set Request to the unified request string.
    //
    ConfigRequest = Request;

    //
    // Check whether Request includes Request Element.
    //
    if (StrStr (Request, L"OFFSET") == NULL) {
      //
      // Check Request Element does exist in Request String
      //
      StrPointer = StrStr (Request, L"PATH");
      if (StrPointer == NULL) {
        return EFI_INVALID_PARAMETER;
      }

      if (StrStr (StrPointer, L"&") == NULL) {
        Size          = (StrLen (Request) + 32 + 1) * sizeof (CHAR16);
        ConfigRequest = AllocateZeroPool (Size);
        ASSERT (ConfigRequest != NULL);
        AllocatedRequest = TRUE;
        UnicodeSPrint (ConfigRequest, Size, L"%s&OFFSET=0&WIDTH=%016LX", Request, (UINT64)BufferSize);
      }
    }
  }

  //
  // Check if requesting Name/Value storage
  //
  if (StrStr (ConfigRequest, L"OFFSET") == NULL) {
    //
    // Don't have any Name/Value storage names
    //
    Status = EFI_SUCCESS;
  } else {
    //
    // Convert buffer data to <ConfigResp> by helper function BlockToConfig()
    //
    Status = HiiConfigRouting->BlockToConfig (
                                              HiiConfigRouting,
                                              ConfigRequest,
                                              (UINT8 *)&PrivateData->VarStoreConfig,
                                              BufferSize,
                                              Results,
                                              Progress
                                              );
  }

  //
  // Free the allocated config request string.
  //
  if (AllocatedRequest) {
    FreePool (ConfigRequest);
  }

  if (ConfigRequestHdr != NULL) {
    FreePool (ConfigRequestHdr);
  }

  //
  // Set Progress string to the original request string.
  //
  if (Request == NULL) {
    *Progress = NULL;
  } else if (StrStr (Request, L"OFFSET") == NULL) {
    *Progress = Request + StrLen (Request);
  }

  return Status;
}

/**
  This function processes the results of changes in configuration.
  @param  This                   Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param  Configuration          A null-terminated Unicode string in <ConfigResp>
                                 format.
  @param  Progress               A pointer to a string filled in with the offset of
                                 the most recent '&' before the first failing
                                 name/value pair (or the beginning of the string if
                                 the failure is in the first name/value pair) or
                                 the terminating NULL if all was successful.
  @retval EFI_SUCCESS            The Results is processed successfully.
  @retval EFI_INVALID_PARAMETER  Configuration is NULL.
  @retval EFI_NOT_FOUND          Routing data doesn't match any storage in this
                                 driver.
**/
EFI_STATUS
EFIAPI
RouteConfig (
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN CONST EFI_STRING                      Configuration,
  OUT      EFI_STRING                      *Progress
  )
{
  EFI_STATUS                       Status;
  UINTN                            BufferSize;
  MEM_INFO_SCREEN_PRIVATE_DATA     *PrivateData;
  EFI_HII_CONFIG_ROUTING_PROTOCOL  *HiiConfigRouting;

  if ((Configuration == NULL) || (Progress == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  PrivateData      = MEM_INFO_SCREEN_PRIVATE_FROM_THIS (This);
  HiiConfigRouting = PrivateData->HiiConfigRouting;
  *Progress        = Configuration;

  //
  // Check routing data in <ConfigHdr>.
  // Note: if only one Storage is used, then this checking could be skipped.
  //
  if (!HiiIsConfigHdrMatch (Configuration, &gMemInfoFormSetGuid, NULL)) {
    return EFI_NOT_FOUND;
  }

  //
  // Get Buffer Storage data from NVParam
  //
  Status = MemInfoNvparamGet (&PrivateData->VarStoreConfig);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  //
  // Check if configuring Name/Value storage
  //
  if (StrStr (Configuration, L"OFFSET") == NULL) {
    //
    // Don't have any Name/Value storage names
    //
    return EFI_SUCCESS;
  }

  //
  // Convert <ConfigResp> to buffer data by helper function ConfigToBlock()
  //
  BufferSize = sizeof (MEM_INFO_VARSTORE_DATA);
  Status     = HiiConfigRouting->ConfigToBlock (
                                                HiiConfigRouting,
                                                Configuration,
                                                (UINT8 *)&PrivateData->VarStoreConfig,
                                                &BufferSize,
                                                Progress
                                                );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  //
  // Store Buffer Storage back to NVParam
  //
  Status = MemInfoNvparamSet (&PrivateData->VarStoreConfig);

  return Status;
}

/**
  This function processes the results of changes in configuration.
  @param  This                   Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param  Action                 Specifies the type of action taken by the browser.
  @param  QuestionId             A unique value which is sent to the original
                                 exporting driver so that it can identify the type
                                 of data to expect.
  @param  Type                   The type of value for the question.
  @param  Value                  A pointer to the data being sent to the original
                                 exporting driver.
  @param  ActionRequest          On return, points to the action requested by the
                                 callback function.
  @retval EFI_SUCCESS            The callback successfully handled the action.
  @retval EFI_INVALID_PARAMETER  Configuration is NULL.
  @retval EFI_UNSUPPORTED        The specified Action is not supported by the
                                 callback.
**/
EFI_STATUS
EFIAPI
DriverCallback (
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL  *This,
  IN       EFI_BROWSER_ACTION              Action,
  IN       EFI_QUESTION_ID                 QuestionId,
  IN       UINT8                           Type,
  IN       EFI_IFR_TYPE_VALUE              *Value,
  OUT      EFI_BROWSER_ACTION_REQUEST      *ActionRequest
  )
{
  MEM_INFO_SCREEN_PRIVATE_DATA  *PrivateData;

  if (((Value == NULL) && (Action != EFI_BROWSER_ACTION_FORM_OPEN)
       && (Action != EFI_BROWSER_ACTION_FORM_CLOSE))
      || (ActionRequest == NULL))
  {
    return EFI_INVALID_PARAMETER;
  }

  PrivateData = MEM_INFO_SCREEN_PRIVATE_FROM_THIS (This);

  switch (Action) {
    case EFI_BROWSER_ACTION_FORM_OPEN:
    case EFI_BROWSER_ACTION_FORM_CLOSE:
      break;

    case EFI_BROWSER_ACTION_DEFAULT_STANDARD:
    case EFI_BROWSER_ACTION_DEFAULT_MANUFACTURING:
      switch (QuestionId) {
        case MEM_INFO_DDR_SPEED_SEL_QUESTION_ID:
          //
          // DDR speed selection default to 2400 MT/s
          //
          Value->u32 = PrivateData->VarStoreConfig.DDRSpeedSel;
          break;

        default:
          break;
      }

      break;

    case EFI_BROWSER_ACTION_RETRIEVE:
    case EFI_BROWSER_ACTION_CHANGING:
    case EFI_BROWSER_ACTION_CHANGED:
    case EFI_BROWSER_ACTION_SUBMITTED:
      break;

    default:
      return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
UpdateMemInfo (
  VOID
  )
{
  MEM_INFO_SCREEN_PRIVATE_DATA  *PrivateData = mPrivateData;
  CHAR16                        Str[MAX_STRING_SIZE];
  UINT64                        I, MemSize, DdrConfig;
  MEMORY_LAYOUT_INFO            MemLayout[8];
  CHAR8                         DdrType[32];

  /* Update max support memory */
  UnicodeSPrint (Str, sizeof (Str), L"%d GB", PLATFORM_DDR_MAX_CAPACITY / GB_SCALE_FACTOR);
  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_MAX_SUPPORT_VALUE),
                Str,
                NULL
                );

  /* Update effective memory */
  if (EFI_ERROR (
                 PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                     PrivateData->PlatformInfoProtocol,
                                                                     "mem_layout",
                                                                     MemLayout,
                                                                     ARRAY_SIZE (MemLayout)
                                                                     )
                 ))
  {
    UnicodeSPrint (Str, sizeof (Str), L"Unknown");
  } else {
    for (I = 0, MemSize = 0; MemLayout[I].PhysicalSize != 0; I++) {
      MemSize += MemLayout[I].PhysicalSize;
    }

    UnicodeSPrint (Str, sizeof (Str), L"%d GB", MemSize / GB_SCALE_FACTOR);
  }

  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_EFFECT_MEM_VALUE),
                Str,
                NULL
                );

  /* Update current DDR type */
  if (EFI_ERROR (
                 PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                     PrivateData->PlatformInfoProtocol,
                                                                     "ddr_type",
                                                                     DdrType,
                                                                     sizeof (DdrType)
                                                                     )
                 ))
  {
    UnicodeSPrint (Str, sizeof (Str), L"%a", PLATFORM_MEMORY_DEFAUL_TYPE);
  } else {
    UnicodeSPrint (Str, sizeof (Str), L"%a", DdrType);
  }

  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_DDR_TYPE_VALUE),
                Str,
                NULL
                );

  /* Update current DDR cs number */
  if (EFI_ERROR (
                 PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                     PrivateData->PlatformInfoProtocol,
                                                                     "ddr_cs_num",
                                                                     &DdrConfig,
                                                                     sizeof (DdrConfig)
                                                                     )
                 ))
  {
    UnicodeSPrint (Str, sizeof (Str), L"%d", PLATFORM_DDR_DEFAUL_CSNUM);
  } else {
    UnicodeSPrint (Str, sizeof (Str), L"%d", DdrConfig);
  }

  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_DDR_CSNUM_VALUE),
                Str,
                NULL
                );

  /* Update current DDR tx odt config */
  if (EFI_ERROR (
                 PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                     PrivateData->PlatformInfoProtocol,
                                                                     "ddr_tx_odt",
                                                                     &DdrConfig,
                                                                     sizeof (DdrConfig)
                                                                     )
                 ))
  {
    UnicodeSPrint (Str, sizeof (Str), L"%d Ohm", PLATFORM_DDR_DEFAUL_TXODT);
  } else {
    UnicodeSPrint (Str, sizeof (Str), L"%d Ohm", DdrConfig);
  }

  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_DDR_TXODT_VALUE),
                Str,
                NULL
                );

  /* Update current DDR speed */
  if (EFI_ERROR (
                 PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                     PrivateData->PlatformInfoProtocol,
                                                                     "ddr_datarate",
                                                                     &DdrConfig,
                                                                     sizeof (DdrConfig)
                                                                     )
                 ))
  {
    UnicodeSPrint (Str, sizeof (Str), L"%d MT/s", PLATFORM_DDR_DEFAUL_DATARATE);
  } else {
    UnicodeSPrint (Str, sizeof (Str), L"%d MT/s", DdrConfig);
  }

  HiiSetString (
                PrivateData->HiiHandle,
                STRING_TOKEN (STR_MEM_INFO_CURRENT_SPEED_VALUE),
                Str,
                NULL
                );

  return EFI_SUCCESS;
}

EFI_STATUS
AddMemorySpeedSelection (
  VOID  *StartOpCodeHandle
  )
{
  VOID                          *OptionsOpCodeHandle;
  MEM_INFO_SCREEN_PRIVATE_DATA  *PrivateData = mPrivateData;
  UINTN                         DdrConfig, I;
  CONST UINT16                  *DataRateStringId, *DataRate;

  // DDR speed array MUST be aligned with configuration in FSBL
  CONST UINT16  DataRateStringIdConfig0[] = {
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_600),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_800),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1066),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1200),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1600),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_2400),
  };
  CONST UINT16  DataRateStringIdConfig1[] = {
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_666),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_888),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1066),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1333),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_1600),
    STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_2666),
  };
  CONST UINT16  DataRateConfig0[] = { 600, 800, 1066, 1200, 1600, 2400 };
  CONST UINT16  DataRateConfig1[] = { 666, 888, 1066, 1333, 1600, 2666 };

  /*
  DDR controller has two sources for clock, DDR PLL1 and DDR PLL2
  PLL2 is fixed at 1600Mhz, PLL1 is set to 1333MHz when datarate is 2666 MT/s
  otherwise PLL1 is set to 1200Mhz
  */
  if (!EFI_ERROR (
                  PrivateData->PlatformInfoProtocol->GetPlatformInfo (
                                                                      PrivateData->PlatformInfoProtocol,
                                                                      "ddr_datarate",
                                                                      &DdrConfig,
                                                                      sizeof (DdrConfig)
                                                                      )
                  )
      && (2666 == DdrConfig))
  {
    DataRateStringId = DataRateStringIdConfig1;
    DataRate         = DataRateConfig1;
  } else {
    DataRateStringId = DataRateStringIdConfig0;
    DataRate         = DataRateConfig0;
  }

  //
  // Create Option OpCode to display speed configuration
  //
  OptionsOpCodeHandle = HiiAllocateOpCodeHandle ();
  ASSERT (OptionsOpCodeHandle != NULL);

  for (I = 0; I < ARRAY_SIZE (DataRateConfig0); I++) {
    HiiCreateOneOfOptionOpCode (
                                OptionsOpCodeHandle,
                                DataRateStringId[I],
                                0,
                                EFI_IFR_NUMERIC_SIZE_4,
                                DataRate[I]
                                );
  }

  HiiCreateOneOfOpCode (
                        StartOpCodeHandle,                                   // Container for dynamic created opcodes
                        MEM_INFO_DDR_SPEED_SEL_QUESTION_ID,                  // Question ID (or call it "key")
                        MEM_INFO_VARSTORE_ID,                                // VarStore ID
                        (UINT16)MEM_INFO_DDR_SPEED_SEL_OFFSET,               // Offset in Buffer Storage
                        STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_PROMPT),     // Question prompt text
                        STRING_TOKEN (STR_MEM_INFO_SPEED_SELECT_HELP),       // Question help text
                        EFI_IFR_FLAG_CALLBACK | EFI_IFR_FLAG_RESET_REQUIRED, // Question flag
                        EFI_IFR_NUMERIC_SIZE_4,                              // Data type of Question Value
                        OptionsOpCodeHandle,                                 // Option Opcode list
                        NULL                                                 // Default Opcode is NULl
                        );

  HiiFreeOpCodeHandle (OptionsOpCodeHandle);

  return EFI_SUCCESS;
}

EFI_STATUS
MemInfoScreenSetup (
  VOID
  )
{
  MEM_INFO_SCREEN_PRIVATE_DATA  *PrivateData = mPrivateData;
  EFI_IFR_GUID_LABEL            *StartLabel;
  EFI_IFR_GUID_LABEL            *EndLabel;
  VOID                          *StartOpCodeHandle;
  VOID                          *EndOpCodeHandle;
  EFI_STATUS                    Status;

  Status = UpdateMemInfo ();
  if (EFI_ERROR (Status)) {
    return Status;
  }

  //
  // Get Buffer Storage data from EFI variable
  //
  Status = MemInfoNvparamGet (&PrivateData->VarStoreConfig);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  SetDdrDatarate (PrivateData->PlatformInfoProtocol, PrivateData->VarStoreConfig.DDRSpeedSel);

  //
  // Initialize the container for dynamic opcodes
  //
  StartOpCodeHandle = HiiAllocateOpCodeHandle ();
  ASSERT (StartOpCodeHandle != NULL);

  EndOpCodeHandle = HiiAllocateOpCodeHandle ();
  ASSERT (EndOpCodeHandle != NULL);

  //
  // Create Hii Extend Label OpCode as the start opcode
  //
  StartLabel = (EFI_IFR_GUID_LABEL *)HiiCreateGuidOpCode (
                                                          StartOpCodeHandle,
                                                          &gEfiIfrTianoGuid,
                                                          NULL,
                                                          sizeof (EFI_IFR_GUID_LABEL)
                                                          );
  StartLabel->ExtendOpCode = EFI_IFR_EXTEND_OP_LABEL;
  StartLabel->Number       = LABEL_UPDATE;

  //
  // Create Hii Extend Label OpCode as the end opcode
  //
  EndLabel = (EFI_IFR_GUID_LABEL *)HiiCreateGuidOpCode (
                                                        EndOpCodeHandle,
                                                        &gEfiIfrTianoGuid,
                                                        NULL,
                                                        sizeof (EFI_IFR_GUID_LABEL)
                                                        );
  EndLabel->ExtendOpCode = EFI_IFR_EXTEND_OP_LABEL;
  EndLabel->Number       = LABEL_END;

  //
  // Create a total mem title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_MAX_SUPPORT),
                       STRING_TOKEN (STR_MEM_INFO_MAX_SUPPORT),
                       STRING_TOKEN (STR_MEM_INFO_MAX_SUPPORT_VALUE)
                       );

  //
  // Create a effective mem title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_EFFECT_MEM),
                       STRING_TOKEN (STR_MEM_INFO_EFFECT_MEM),
                       STRING_TOKEN (STR_MEM_INFO_EFFECT_MEM_VALUE)
                       );

  //
  // Create a current ddr type title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_DDR_TYPE),
                       STRING_TOKEN (STR_MEM_INFO_DDR_TYPE),
                       STRING_TOKEN (STR_MEM_INFO_DDR_TYPE_VALUE)
                       );

  //
  // Create a current ddr cs number title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_DDR_CSNUM),
                       STRING_TOKEN (STR_MEM_INFO_DDR_CSNUM),
                       STRING_TOKEN (STR_MEM_INFO_DDR_CSNUM_VALUE)
                       );

  //
  // Create a current ddr tx odt title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_DDR_TXODT),
                       STRING_TOKEN (STR_MEM_INFO_DDR_TXODT),
                       STRING_TOKEN (STR_MEM_INFO_DDR_TXODT_VALUE)
                       );

  //
  // Create a current speed title
  //
  HiiCreateTextOpCode (
                       StartOpCodeHandle,
                       STRING_TOKEN (STR_MEM_INFO_CURRENT_SPEED),
                       STRING_TOKEN (STR_MEM_INFO_CURRENT_SPEED),
                       STRING_TOKEN (STR_MEM_INFO_CURRENT_SPEED_VALUE)
                       );

  Status = AddMemorySpeedSelection (StartOpCodeHandle);
  ASSERT_EFI_ERROR (Status);

  HiiUpdateForm (
                 PrivateData->HiiHandle, // HII handle
                 &gMemInfoFormSetGuid,   // Formset GUID
                 MEM_INFO_FORM_ID,       // Form ID
                 StartOpCodeHandle,      // Label for where to insert opcodes
                 EndOpCodeHandle         // Insert data
                 );

  HiiFreeOpCodeHandle (StartOpCodeHandle);
  HiiFreeOpCodeHandle (EndOpCodeHandle);

  return Status;
}

EFI_STATUS
MemInfoScreenInitialize (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS                       Status;
  EFI_HII_HANDLE                   HiiHandle;
  EFI_HII_CONFIG_ROUTING_PROTOCOL  *HiiConfigRouting;
  BOOLEAN                          ActionFlag;
  EFI_STRING                       ConfigRequestHdr;

  //
  // Initialize driver private data
  //
  mPrivateData = AllocateZeroPool (sizeof (MEM_INFO_SCREEN_PRIVATE_DATA));
  if (mPrivateData == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  mPrivateData->Signature = MEM_INFO_SCREEN_PRIVATE_DATA_SIGNATURE;

  mPrivateData->ConfigAccess.ExtractConfig = ExtractConfig;
  mPrivateData->ConfigAccess.RouteConfig   = RouteConfig;
  mPrivateData->ConfigAccess.Callback      = DriverCallback;

  //
  // Locate ConfigRouting protocol
  //
  Status = gBS->LocateProtocol (&gEfiHiiConfigRoutingProtocolGuid, NULL, (VOID **)&HiiConfigRouting);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  mPrivateData->HiiConfigRouting = HiiConfigRouting;

  Status = gBS->InstallMultipleProtocolInterfaces (
                                                   &DriverHandle,
                                                   &gEfiDevicePathProtocolGuid,
                                                   &mHiiVendorDevicePath,
                                                   &gEfiHiiConfigAccessProtocolGuid,
                                                   &mPrivateData->ConfigAccess,
                                                   NULL
                                                   );
  ASSERT_EFI_ERROR (Status);

  mPrivateData->DriverHandle = DriverHandle;

  //
  // Publish our HII data
  //
  HiiHandle = HiiAddPackages (
                              &gMemInfoFormSetGuid,
                              DriverHandle,
                              MemInfoDxeStrings,
                              MemInfoScreenVfrBin,
                              NULL
                              );
  if (HiiHandle == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  mPrivateData->HiiHandle = HiiHandle;

  Status = gBS->LocateProtocol (
                                &gSpacemitPlatformInfoProtocolGuid,
                                NULL,
                                (void **)&mPrivateData->PlatformInfoProtocol
                                );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Fail to locate PlatformInfo protocol %r\n", Status));
    MemInfoScreenUnload (ImageHandle);
    return Status;
  }

  //
  // Try to read NV config EFI variable first
  //
  ConfigRequestHdr = HiiConstructConfigHdr (
                                            &gMemInfoFormSetGuid,
                                            MEM_INFO_VARSTORE_NAME,
                                            DriverHandle
                                            );
  ASSERT (ConfigRequestHdr != NULL);

  //
  // Validate Current Setting
  //
  ActionFlag = HiiValidateSettings (ConfigRequestHdr);
  if (!ActionFlag) {
    MemInfoScreenUnload (ImageHandle);
    return EFI_INVALID_PARAMETER;
  }

  FreePool (ConfigRequestHdr);

  Status = MemInfoScreenSetup ();
  ASSERT_EFI_ERROR (Status);

  return EFI_SUCCESS;
}

EFI_STATUS
MemInfoScreenUnload (
  IN EFI_HANDLE  ImageHandle
  )
{
  ASSERT (mPrivateData != NULL);

  if (DriverHandle != NULL) {
    gBS->UninstallMultipleProtocolInterfaces (
                                              DriverHandle,
                                              &gEfiDevicePathProtocolGuid,
                                              &mHiiVendorDevicePath,
                                              &gEfiHiiConfigAccessProtocolGuid,
                                              &mPrivateData->ConfigAccess,
                                              NULL
                                              );
    DriverHandle = NULL;
  }

  if (mPrivateData->HiiHandle != NULL) {
    HiiRemovePackages (mPrivateData->HiiHandle);
  }

  FreePool (mPrivateData);
  mPrivateData = NULL;

  return EFI_SUCCESS;
}
