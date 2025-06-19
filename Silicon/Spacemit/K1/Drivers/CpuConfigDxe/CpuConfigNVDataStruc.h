/** @file

  Copyright (c) 2020 - 2021, Ampere Computing LLC. All rights reserved.<BR>
  Copyright (c) 2025, Spacemit Ltd. All rights reserved.<BR>

  SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef CPU_CONFIG_NV_DATA_STRUC_H_
#define CPU_CONFIG_NV_DATA_STRUC_H_

#define CPU_CONFIGURATION_FORMSET_GUID                                           \
{                                                                                \
  0x5bc24dc9, 0xe630, 0x4eb0, { 0xb9, 0xe3, 0x4a, 0x77, 0x5c, 0xf1, 0x33, 0x63 } \
}

#pragma pack(1)
typedef struct {
  UINT32 CpuOverClockingMode;
} CPU_VARSTORE_DATA;

#pragma pack()

#endif /* CPU_CONFIG_NV_DATA_STRUC_H_ */
