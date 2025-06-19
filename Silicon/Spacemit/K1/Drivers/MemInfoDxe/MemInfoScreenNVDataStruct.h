/** @file

  Copyright (c) 2020 - 2021, Ampere Computing LLC. All rights reserved.<BR>
  Copyright (c) 2025, Spacemit Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef MEM_INFO_SCREEN_NV_DATA_STRUCT_H_
#define MEM_INFO_SCREEN_NV_DATA_STRUCT_H_

#define MEM_INFO_VARSTORE_NAME        L"MemInfoIfrNVData"
#define MEM_INFO_VARSTORE_ID          0x1234
#define MEM_INFO_FORM_ID              0x1235

#define MEM_INFO_FORM_SET_GUID                    { 0x51e8a52a, 0xf23c, 0x431a, { 0x9d, 0x68, 0xd4, 0x4b, 0xa3, 0xd0, 0x12, 0xac } }

#pragma pack(1)

//
// NV data structure definition
//
typedef struct {
  UINT32 DDRSpeedSel;
} MEM_INFO_VARSTORE_DATA;

//
// Labels definition
//
#define LABEL_UPDATE             0x2223
#define LABEL_END                0x2224

#pragma pack()

#endif
