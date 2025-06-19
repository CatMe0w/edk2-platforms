/** @file
 *
 *  Static SMBIOS Table for the Spacemit K1 platform
 *  Derived from EmulatorPkg package
 *
 *  Note - Current add SMBIOS structures:
 *    Processor Information (Type 4) - CPU Driver
 *    Cache Information (Type 7) - For cache that is external to processor
 *    Physical Memory Array (Type 16)
 *    Memory Device (Type 17) - For each socketed system-memory Device
 *    Memory Array Mapped Address (Type 19) - One per contiguous block per Physical Memroy Array
 *
 *  Copyright (c) 2017-2018, Andrey Warkentin <andrey.warkentin@gmail.com>
 *  Copyright (c) 2013, Linaro.org
 *  Copyright (c) 2012, Apple Inc. All rights reserved.<BR>
 *  Copyright (c) Microsoft Corporation. All rights reserved.
 *  Copyright (c) 2020, ARM Limited. All rights reserved.
 *  Copyright (c) 2025, Spacemit Limited. All rights reserved.
 *
 *  SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 **/

#include <Base.h>
#include <IndustryStandard/SmBios.h>
#include <Protocol/Smbios.h>
#include <Library/DebugLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/PrintLib.h>
#include <Protocol/PlatformInfo.h>

#define MAX_CPU_HART_NUM   8
#define MAX_CPU_CLOCK      1800000000
#define CURRENT_CPU_CLOCK  1600000000

STATIC PLATFORM_INFO_PROTOCOL  *mPlatformInfoProtocol = NULL;

/***********************************************************************
        SMBIOS data definition  TYPE4  Processor Information
************************************************************************/
SMBIOS_TABLE_TYPE4  mProcessorInfoType4 = {
  { EFI_SMBIOS_TYPE_PROCESSOR_INFORMATION, sizeof (SMBIOS_TABLE_TYPE4), 0    },
  0,                               // Socket String
  CentralProcessor,                // ProcessorType;          ///< The enumeration value from PROCESSOR_TYPE_DATA.
  ProcessorFamilyIndicatorFamily2, // ProcessorFamily;        ///< The enumeration value from PROCESSOR_FAMILY2_DATA.
  1,                               // ProcessorManufacture String;
  {
    // ProcessorId;
    { 0x00,                                  0x00,                        0x00, 0x00},
    { 0x00,                                  0x00,                        0x00, 0x00}
  },
  2,                      // ProcessorVersion String;
  {
    // Voltage;
    0,  // ProcessorVoltageCapability5V        :1;
    0,  // ProcessorVoltageCapability3_3V      :1;
    1,  // ProcessorVoltageCapability2_9V      :1;
    0,  // ProcessorVoltageCapabilityReserved  :1; ///< Bit 3, must be zero.
    0,  // ProcessorVoltageReserved            :3; ///< Bits 4-6, must be zero.
    0   // ProcessorVoltageIndicateLegacy      :1;
  },
  0,                      // ExternalClock;
  0,                      // MaxSpeed;
  0,                      // CurrentSpeed;
  0x41,                   // Status;
  ProcessorUpgradeNone,   // ProcessorUpgrade;         ///< The enumeration value from PROCESSOR_UPGRADE.
  0xFFFF,                 // L1CacheHandle;
  0xFFFF,                 // L2CacheHandle;
  0xFFFF,                 // L3CacheHandle;
  0,                      // SerialNumber;
  0,                      // AssetTag;
  0,                      // PartNumber;
  4,                      // CoreCount;
  4,                      // EnabledCoreCount;
  4,                      // ThreadCount;
  0x6C,                   // ProcessorCharacteristics; ///< The enumeration value from PROCESSOR_CHARACTERISTIC_FLAGS
  // ProcessorReserved1              :1;
  // ProcessorUnknown                :1;
  // Processor64BitCapble            :1;
  // ProcessorMultiCore              :1;
  // ProcessorHardwareThread         :1;
  // ProcessorExecuteProtection      :1;
  // ProcessorEnhancedVirtualization :1;
  // ProcessorPowerPerformanceCtrl    :1;
  // Processor128bitCapble            :1;
  // ProcessorReserved2               :7;
  ProcessorFamilyRiscVRV64, // RISCV64 Processor Family;
  0,                        // CoreCount2;
  0,                        // EnabledCoreCount2;
  0,                        // ThreadCount2;
};

CHAR8  *mProcessorInfoType4Strings[] = {
  "Spacemit",
  "X60",
  NULL
};

/***********************************************************************
        SMBIOS data definition  TYPE7  Cache Information
************************************************************************/
SMBIOS_TABLE_TYPE7  mCacheInfoType7_L1I = {
  { EFI_SMBIOS_TYPE_CACHE_INFORMATION, sizeof (SMBIOS_TABLE_TYPE7), 0 },
  1,                        // SocketDesignation String
  0x380,                    // Cache Configuration
  // Cache Level        :3  (L1)
  // Cache Socketed     :1  (Not Socketed)
  // Reserved           :1
  // Location           :2  (Internal)
  // Enabled/Disabled   :1  (Enabled)
  // Operational Mode   :2  (Unknown)
  // Reserved           :6
  0x0020,                   // Maximum Size (32KB with 1K granularity)
  0x0020,                   // Install Size (32KB with 1K granularity)
  {
    // Supported SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  {
    // Current SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  0,                      // Cache Speed unknown
  CacheErrorNone,         // Error Correction
  CacheTypeInstruction,   // System Cache Type
  CacheAssociativity4Way, // Associativity
  0x0020,                 // Maximum Size (32KB with 1K granularity)
  0x0020,                 // Install Size (32KB with 1K granularity)
};
CHAR8               *mCacheInfoType7Strings_L1I[] = {
  "L1 Instruction",
  NULL
};

SMBIOS_TABLE_TYPE7  mCacheInfoType7_L1D = {
  { EFI_SMBIOS_TYPE_CACHE_INFORMATION, sizeof (SMBIOS_TABLE_TYPE7), 0 },
  1,                        // SocketDesignation String
  0x180,                    // Cache Configuration
  // Cache Level        :3  (L1)
  // Cache Socketed     :1  (Not Socketed)
  // Reserved           :1
  // Location           :2  (Internal)
  // Enabled/Disabled   :1  (Enabled)
  // Operational Mode   :2  (WB)
  // Reserved           :6
  0x0020,                   // Maximum Size (32KB with 1K granularity)
  0x0020,                   // Install Size (32KB with 1K granularity)
  {
    // Supported SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  {
    // Current SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  0,                      // Cache Speed unknown
  CacheErrorNone,         // Error Correction
  CacheTypeData,          // System Cache Type
  CacheAssociativity4Way, // Associativity
  0x0020,                 // Maximum Size (32KB with 1K granularity)
  0x0020,                 // Install Size (32KB with 1K granularity)
};
CHAR8               *mCacheInfoType7Strings_L1D[] = {
  "L1 Data",
  NULL
};

SMBIOS_TABLE_TYPE7  mCacheInfoType7_L2 = {
  { EFI_SMBIOS_TYPE_CACHE_INFORMATION, sizeof (SMBIOS_TABLE_TYPE7), 0 },
  1,                        // SocketDesignation String
  0x0181,                   // Cache Configuration
  // Cache Level        :3  (L2)
  // Cache Socketed     :1  (Not Socketed)
  // Reserved           :1
  // Location           :2  (Internal)
  // Enabled/Disabled   :1  (Enabled)
  // Operational Mode   :2  (WB)
  // Reserved           :6
  0x0200,                   // Maximum Size (512KB with 1K granularity)
  0x0200,                   // Install Size (512KB with 1K granularity)
  {
    // Supported SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  {
    // Current SRAM Type
    0,  // Other             :1
    0,  // Unknown           :1
    0,  // NonBurst          :1
    1,  // Burst             :1
    0,  // PiplelineBurst    :1
    1,  // Synchronous       :1
    0,  // Asynchronous      :1
    0   // Reserved          :9
  },
  0,                       // Cache Speed unknown
  CacheErrorNone,          // Error Correction Multi
  CacheTypeUnified,        // System Cache Type
  CacheAssociativity16Way, // Associativity
  0x0200,                  // Maximum Size (512KB with 1K granularity)
  0x0200,                  // Install Size (512KB with 1K granularity)
};
CHAR8               *mCacheInfoType7Strings_L2[] = {
  "L2",
  NULL
};

/***********************************************************************
        SMBIOS data definition  TYPE16  Physical Memory ArrayInformation
************************************************************************/
SMBIOS_TABLE_TYPE16  mPhyMemArrayInfoType16 = {
  { EFI_SMBIOS_TYPE_PHYSICAL_MEMORY_ARRAY, sizeof (SMBIOS_TABLE_TYPE16), 0 },
  MemoryArrayLocationSystemBoard, // Location;                       ///< The enumeration value from MEMORY_ARRAY_LOCATION.
  MemoryArrayUseSystemMemory,     // Use;                            ///< The enumeration value from MEMORY_ARRAY_USE.
  MemoryErrorCorrectionNone,      // MemoryErrorCorrection;          ///< The enumeration value from MEMORY_ERROR_CORRECTION.
  0x00000000,                     // MaximumCapacity;
  0xFFFE,                         // MemoryErrorInformationHandle;
  1,                              // NumberOfMemoryDevices;
  0x00000000ULL,                  // ExtendedMaximumCapacity;
};
CHAR8                *mPhyMemArrayInfoType16Strings[] = {
  NULL
};

/***********************************************************************
        SMBIOS data definition  TYPE17  Memory Device Information
************************************************************************/
SMBIOS_TABLE_TYPE17  mMemDevInfoType17 = {
  { EFI_SMBIOS_TYPE_MEMORY_DEVICE, sizeof (SMBIOS_TABLE_TYPE17), 0 },
  0,                    // MemoryArrayHandle; // Should match SMBIOS_TABLE_TYPE16.Handle, initialized at runtime, refer to PhyMemArrayInfoUpdateSmbiosType16()
  0xFFFE,               // MemoryErrorInformationHandle; (not provided)
  0xFFFF,               // TotalWidth; (unknown)
  0xFFFF,               // DataWidth; (unknown)
  0xFFFF,               // Size; // When bit 15 is 0: Size in MB
                        // When bit 15 is 1: Size in KB, and continues in ExtendedSize
                        // initialized at runtime, refer to PhyMemArrayInfoUpdateSmbiosType16()
  MemoryFormFactorChip, // FormFactor;                     ///< The enumeration value from MEMORY_FORM_FACTOR.
  0,                    // DeviceSet;
  1,                    // DeviceLocator String
  0,                    // BankLocator String
  MemoryTypeLpddr4,     // MemoryType;                     ///< The enumeration value from MEMORY_DEVICE_TYPE.
  {
    // TypeDetail;
    0,  // Reserved        :1;
    0,  // Other           :1;
    1,  // Unknown         :1;
    0,  // FastPaged       :1;
    0,  // StaticColumn    :1;
    0,  // PseudoStatic    :1;
    0,  // Rambus          :1;
    0,  // Synchronous     :1;
    0,  // Cmos            :1;
    0,  // Edo             :1;
    0,  // WindowDram      :1;
    0,  // CacheDram       :1;
    0,  // Nonvolatile     :1;
    0,  // Registered      :1;
    0,  // Unbuffered      :1;
    0,  // Reserved1       :1;
  },
  0,                    // Speed; (unknown)
  2,                    // Manufacturer String
  0,                    // SerialNumber String
  0,                    // AssetTag String
  0,                    // PartNumber String
  0,                    // Attributes; (unknown rank)
  0,                    // ExtendedSize; (since Size < 32GB-1)
  0,                    // ConfiguredMemoryClockSpeed; (unknown)
  0,                    // MinimumVoltage; (unknown)
  0,                    // MaximumVoltage; (unknown)
  0,                    // ConfiguredVoltage; (unknown)
  MemoryTechnologyDram, // MemoryTechnology                 ///< The enumeration value from MEMORY_DEVICE_TECHNOLOGY
  {
    // MemoryOperatingModeCapability
    {
      0, // Reserved                        :1;
      0, // Other                           :1;
      0, // Unknown                         :1;
      1, // VolatileMemory                  :1;
      0, // ByteAccessiblePersistentMemory  :1;
      0, // BlockAccessiblePersistentMemory :1;
      0  // Reserved                        :10;
    }
  },
  0,                     // FirwareVersion
  0,                     // ModuleManufacturerID (unknown)
  0,                     // ModuleProductID (unknown)
  0,                     // MemorySubsystemControllerManufacturerID (unknown)
  0,                     // MemorySubsystemControllerProductID (unknown)
  0,                     // NonVolatileSize
  0xFFFFFFFFFFFFFFFFULL, // VolatileSize // initialized at runtime, refer to PhyMemArrayInfoUpdateSmbiosType16()
  0,                     // CacheSize
  0,                     // LogicalSize (since MemoryType is not MemoryTypeLogicalNonVolatileDevice)
  0,                     // ExtendedSpeed,
  0                      // ExtendedConfiguredMemorySpeed
};

CHAR8  *mMemDevInfoType17Strings[] = {
  "SDRAM",
  "Unknown",
  NULL
};

/***********************************************************************
        SMBIOS data definition  TYPE19  Memory Array Mapped Address Information
************************************************************************/
SMBIOS_TABLE_TYPE19  mMemArrMapInfoType19 = {
  { EFI_SMBIOS_TYPE_MEMORY_ARRAY_MAPPED_ADDRESS, sizeof (SMBIOS_TABLE_TYPE19), 0 },
  0x00000000, // StartingAddress;
  0x00000000, // EndingAddress;
  0,          // MemoryArrayHandle; // Should match SMBIOS_TABLE_TYPE16.Handle, initialized at runtime, refer to PhyMemArrayInfoUpdateSmbiosType16()
  1,          // PartitionWidth;
  0,          // ExtendedStartingAddress;  // not used
  0,          // ExtendedEndingAddress;    // not used
};

CHAR8  *mMemArrMapInfoType19Strings[] = {
  NULL
};

/**

   Create SMBIOS record.

   Converts a fixed SMBIOS structure and an array of pointers to strings into
   an SMBIOS record where the strings are cat'ed on the end of the fixed record
   and terminated via a double NULL and add to SMBIOS table.

   SMBIOS_TABLE_TYPE32 gSmbiosType12 = {
   { EFI_SMBIOS_TYPE_SYSTEM_CONFIGURATION_OPTIONS, sizeof (SMBIOS_TABLE_TYPE12), 0 },
   1 // StringCount
   };

   CHAR8 *gSmbiosType12Strings[] = {
   "Not Found",
   NULL
   };

   ...

   LogSmbiosData (
   (EFI_SMBIOS_TABLE_HEADER*)&gSmbiosType12,
   gSmbiosType12Strings
   );

   @param  Template    Fixed SMBIOS structure, required.
   @param  StringPack  Array of strings to convert to an SMBIOS string pack.
   NULL is OK.
   @param  DataSmbiosHandle  The new SMBIOS record handle.
   NULL is OK.
**/
EFI_STATUS
EFIAPI
LogSmbiosData (
  IN  EFI_SMBIOS_TABLE_HEADER  *Template,
  IN  CHAR8                    **StringPack,
  OUT EFI_SMBIOS_HANDLE        *DataSmbiosHandle
  )
{
  EFI_STATUS               Status;
  EFI_SMBIOS_PROTOCOL      *Smbios;
  EFI_SMBIOS_HANDLE        SmbiosHandle;
  EFI_SMBIOS_TABLE_HEADER  *Record;
  UINTN                    Index;
  UINTN                    StringSize;
  UINTN                    Size;
  CHAR8                    *Str;

  //
  // Locate Smbios protocol.
  //
  Status = gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, (VOID **)&Smbios);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Calculate the size of the fixed record and optional string pack
  Size = Template->Length;
  if (StringPack == NULL) {
    // At least a double null is required
    Size += 2;
  } else {
    for (Index = 0; StringPack[Index] != NULL; Index++) {
      StringSize = AsciiStrSize (StringPack[Index]);
      Size      += StringSize;
    }

    if (StringPack[0] == NULL) {
      // At least a double null is required
      Size += 1;
    }

    // Don't forget the terminating double null
    Size += 1;
  }

  // Copy over Template
  Record = (EFI_SMBIOS_TABLE_HEADER *)AllocateZeroPool (Size);
  if (Record == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  CopyMem (Record, Template, Template->Length);

  // Append string pack
  Str = ((CHAR8 *)Record) + Record->Length;

  for (Index = 0; StringPack[Index] != NULL; Index++) {
    StringSize = AsciiStrSize (StringPack[Index]);
    CopyMem (Str, StringPack[Index], StringSize);
    Str += StringSize;
  }

  *Str         = 0;
  SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  Status       = Smbios->Add (
                              Smbios,
                              gImageHandle,
                              &SmbiosHandle,
                              Record
                              );

  if ((Status == EFI_SUCCESS) && (DataSmbiosHandle != NULL)) {
    *DataSmbiosHandle = SmbiosHandle;
  }

  ASSERT_EFI_ERROR (Status);
  FreePool (Record);
  return Status;
}

/***********************************************************************
        SMBIOS data update  TYPE4  Processor Information
************************************************************************/
VOID
ProcessorInfoUpdateSmbiosType4 (
  IN UINTN  MaxCpus
  )
{
  UINT32  Rate;

  //   UINT64   *ProcessorId;
  //   SBI_RET  Ret;

  mProcessorInfoType4.CoreCount         = (UINT8)MaxCpus;
  mProcessorInfoType4.CoreCount2        = (UINT8)MaxCpus;
  mProcessorInfoType4.EnabledCoreCount  = (UINT8)MaxCpus;
  mProcessorInfoType4.EnabledCoreCount2 = (UINT8)MaxCpus;
  mProcessorInfoType4.ThreadCount       = (UINT8)MaxCpus;
  mProcessorInfoType4.ThreadCount2      = (UINT8)MaxCpus;

  Rate                         = MAX_CPU_CLOCK;
  mProcessorInfoType4.MaxSpeed = Rate / 1000000;
  DEBUG ((DEBUG_INFO, "Max CPU speed: %uHz\n", Rate));

  Rate                             = CURRENT_CPU_CLOCK;
  mProcessorInfoType4.CurrentSpeed = Rate / 1000000;
  DEBUG ((DEBUG_INFO, "Current CPU speed: %uHz\n", Rate));

  //   ProcessorId  = (UINT64 *)&(mProcessorInfoType4.ProcessorId);
  //   Ret = SbiCall (SBI_EXT_BASE, SBI_EXT_BASE_GET_MVENDORID, 1, Time);
  //   *ProcessorId = Ret.Value;

  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mProcessorInfoType4, mProcessorInfoType4Strings, NULL);
}

/***********************************************************************
        SMBIOS data update  TYPE7  Cache Information
************************************************************************/
VOID
CacheInfoUpdateSmbiosType7 (
  VOID
  )
{
  EFI_SMBIOS_HANDLE  SmbiosHandle;

  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mCacheInfoType7_L1I, mCacheInfoType7Strings_L1I, NULL);

  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mCacheInfoType7_L1D, mCacheInfoType7Strings_L1D, &SmbiosHandle);
  // Set Type4 L1CacheHandle to point to the newly added L1 Data Cache
  mProcessorInfoType4.L1CacheHandle = (UINT16)SmbiosHandle;

  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mCacheInfoType7_L2, mCacheInfoType7Strings_L2, &SmbiosHandle);
  // Set Type4 L2CacheHandle to point to the newly added L2 Cache
  mProcessorInfoType4.L2CacheHandle = (UINT16)SmbiosHandle;
}

/***********************************************************************
        SMBIOS data update  TYPE16  Physical Memory Array Information
************************************************************************/
VOID
PhyMemArrayInfoUpdateSmbiosType16 (
  VOID
  )
{
  EFI_SMBIOS_HANDLE   MemArraySmbiosHandle;
  EFI_STATUS          Status;
  UINT64              I, MemSize;
  MEMORY_LAYOUT_INFO  MemLayout[8];

  //
  // Update memory size fields:
  //  - Type 16 MaximumCapacity in KB
  //  - Type 17 size in MB (since bit 15 = 0)
  //  - Type 17 VolatileSize in Bytes
  //

  Status = mPlatformInfoProtocol->GetPlatformInfo (
                                                   mPlatformInfoProtocol,
                                                   "mem_layout",
                                                   MemLayout,
                                                   ARRAY_SIZE (MemLayout)
                                                   );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "Couldn't get the board memory size - defaulting to 512 MB: %r\n", Status));
    // The minimum RAM size used on any K1 model is 512 MB
    mMemDevInfoType17.Size = 512;
  } else {
    for (I = 0, MemSize = 0; MemLayout[I].PhysicalSize != 0; I++) {
      MemSize += MemLayout[I].PhysicalSize;
    }

    mMemDevInfoType17.Size = MemSize / 0x100000; // Size in MB
  }

  mPhyMemArrayInfoType16.MaximumCapacity = mMemDevInfoType17.Size * 1024;                    // Size in KB
  mMemDevInfoType17.VolatileSize         = MultU64x32 (mMemDevInfoType17.Size, 1024 * 1024); // Size in Bytes

  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mPhyMemArrayInfoType16, mPhyMemArrayInfoType16Strings, &MemArraySmbiosHandle);

  //
  // Update the memory device information and memory array map with the newly added type 16 handle
  //
  mMemDevInfoType17.MemoryArrayHandle    = MemArraySmbiosHandle;
  mMemArrMapInfoType19.MemoryArrayHandle = MemArraySmbiosHandle;
}

/***********************************************************************
        SMBIOS data update  TYPE17  Memory Device Information
************************************************************************/
VOID
MemDevInfoUpdateSmbiosType17 (
  VOID
  )
{
  LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mMemDevInfoType17, mMemDevInfoType17Strings, NULL);
}

/***********************************************************************
        SMBIOS data update  TYPE19  Memory Array Map Information
************************************************************************/
VOID
MemArrMapInfoUpdateSmbiosType19 (
  VOID
  )
{
  EFI_STATUS          Status;
  UINT64              I, MemSize;
  MEMORY_LAYOUT_INFO  MemLayout[8];

  Status = mPlatformInfoProtocol->GetPlatformInfo (
                                                   mPlatformInfoProtocol,
                                                   "mem_layout",
                                                   MemLayout,
                                                   ARRAY_SIZE (MemLayout)
                                                   );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_WARN, "Couldn't get the board memory size - defaulting to 512 MB: %r\n", Status));
    // The memory layout used in all known K1 SoC's starts at 0
    MemLayout[0].PhysicalAddress = 0;
    // The minimum RAM size used on any K1 model is 512 MByte
    MemLayout[0].PhysicalSize = 512 * 0x100000;

    MemLayout[1].PhysicalAddress = 0;
    MemLayout[1].PhysicalSize    = 0;
  }

  for (I = 0; MemLayout[I].PhysicalSize != 0; I++) {
    // Note: Type 19 addresses are expressed in KB, not bytes
    mMemArrMapInfoType19.StartingAddress = MemLayout[I].PhysicalAddress / 1024;
    MemSize                              = MemLayout[I].PhysicalSize / 1024;
    mMemArrMapInfoType19.EndingAddress   = mMemArrMapInfoType19.StartingAddress + MemSize - 1;
    LogSmbiosData ((EFI_SMBIOS_TABLE_HEADER *)&mMemArrMapInfoType19, mMemArrMapInfoType19Strings, NULL);
  }
}

/***********************************************************************
        Driver Entry
************************************************************************/
EFI_STATUS
EFIAPI
PlatformSmbiosDriverEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  Status = gBS->LocateProtocol (
                                &gSpacemitPlatformInfoProtocolGuid,
                                NULL,
                                (void **)&mPlatformInfoProtocol
                                );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Fail to locate PlatformInfo protocol %r\n", Status));
    return Status;
  }

  CacheInfoUpdateSmbiosType7 ();                     // Add Type 7 first to get Cache handle for use in Type 4
  ProcessorInfoUpdateSmbiosType4 (MAX_CPU_HART_NUM); // One example for creating and updating

  PhyMemArrayInfoUpdateSmbiosType16 ();
  MemDevInfoUpdateSmbiosType17 ();
  MemArrMapInfoUpdateSmbiosType19 ();

  return EFI_SUCCESS;
}
