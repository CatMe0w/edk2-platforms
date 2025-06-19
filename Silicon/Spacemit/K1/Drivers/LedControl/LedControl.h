/**
*
*  Copyright (c) 2024, SpacemiT Co., Ltd. All rights reserved.
*
*  SPDX-License-Identifier: BSD-2-Clause-Patent
*
**/

#ifndef __LED_CONTROL_H__
#define __LED_CONTROL_H__

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/TimerLib.h>
#include <Library/PcdLib.h>
#include <Protocol/EmbeddedGpio.h>

#include "LedPcdConfig.h"

// LED control structure
typedef struct {
  UINT32     GpioPin;       // GPIO pin connected to LED
  BOOLEAN    ActiveState;   // LED active state (TRUE=high active, FALSE=low active)
  BOOLEAN    IsInitialized; // Initialization status
} LED_CONTROL;

// LED blink pattern structure
typedef struct {
  UINT32     BlinkCount;  // Number of blinks
  UINT32     ShortTimeMs; // Short blink duration (milliseconds)
  UINT32     PauseTimeMs; // Interval between blinks (milliseconds)
  UINT32     LongTimeMs;  // Long on duration (milliseconds)
  BOOLEAN    Repeat;      // Whether to repeat the pattern
} LED_BLINK_PATTERN;

// Define the LED Control Protocol GUID
#define LED_CONTROL_PROTOCOL_GUID \
  { 0x25E46BD7, 0x3ED8, 0xBBC0, { 0x2B, 0x4A, 0xFA, 0xD5, 0x2B, 0x1B, 0x65, 0x75 } }

extern EFI_GUID gLedControlProtocolGuid;

// LED Control Protocol structure
typedef struct _LED_CONTROL_PROTOCOL {
  // Turn LED on
  EFI_STATUS (EFIAPI *TurnOn) (
    IN UINT32  LedIndex
  );
  
  // Turn LED off
  EFI_STATUS (EFIAPI *TurnOff) (
    IN UINT32  LedIndex
  );
  
  // Blink LED with pattern
  EFI_STATUS (EFIAPI *Blink) (
    IN UINT32  LedIndex,
    IN UINT32  Pattern
  );
} LED_CONTROL_PROTOCOL;

/**
 * Initialize LED control
 *
 * @param[in] LedIndex     LED index (0-based)
 *
 * @retval EFI_SUCCESS     Initialization successful
 * @retval EFI_NOT_FOUND   GPIO protocol not found
 * @retval Others          Initialization failed
 */
EFI_STATUS
EFIAPI
LedInitialize (
  IN UINT32  LedIndex
  );

/**
 * Initialize LED with specified GPIO pin
 *
 * @param[in] GpioPin      GPIO pin number
 * @param[in] ActiveState  LED active state (TRUE=high active, FALSE=low active)
 *
 * @retval EFI_SUCCESS     Initialization successful
 * @retval Others          Initialization failed
 */
EFI_STATUS
EFIAPI
LedInitializeEx (
  IN UINT32   GpioPin,
  IN BOOLEAN  ActiveState
  );

/**
 * Set LED state
 *
 * @param[in] LedIndex     LED index (0-based)
 * @param[in] State        LED state (TRUE=on, FALSE=off)
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedSetState (
  IN UINT32   LedIndex,
  IN BOOLEAN  State
  );

/**
 * Set LED state for specified GPIO pin
 *
 * @param[in] GpioPin      GPIO pin number
 * @param[in] State        LED state (TRUE=on, FALSE=off)
 * @param[in] ActiveState  LED active state (TRUE=high active, FALSE=low active)
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedSetStateEx (
  IN UINT32   GpioPin,
  IN BOOLEAN  State,
  IN BOOLEAN  ActiveState
  );

/**
 * Execute LED blink pattern
 *
 * @param[in] LedIndex     LED index (0-based)
 * @param[in] Pattern      Predefined blink pattern
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedBlink (
  IN UINT32  LedIndex,
  IN UINT32  Pattern
  );

/**
 * Execute custom LED blink pattern
 *
 * @param[in] LedIndex     LED index (0-based)
 * @param[in] BlinkPattern Blink pattern parameters
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedBlinkEx (
  IN UINT32             LedIndex,
  IN LED_BLINK_PATTERN  *BlinkPattern
  );

/**
 * Stop LED blinking
 *
 * @param[in] LedIndex     LED index (0-based)
 * @param[in] FinalState   Final LED state after stopping (TRUE=on, FALSE=off)
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedStopBlink (
  IN UINT32   LedIndex,
  IN BOOLEAN  FinalState
  );

/**
 * Indicate system status
 *
 * @param[in] StatusCode   Status code (1-6, corresponding to different blink patterns)
 *
 * @retval EFI_SUCCESS     Operation successful
 * @retval Others          Operation failed
 */
EFI_STATUS
EFIAPI
LedIndicateStatus (
  IN UINT32  StatusCode
  );

#endif // __LED_CONTROL_H__
