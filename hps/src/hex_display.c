/*
 * Robert Mwangi
 * SWE-350
 * December 3, 2026
 * Parking Occupancy Management System
 *
 * File: hex_display.c
 *
 * Purpose:
 * Control the DE10-Standard's six seven-segment HEX displays
 * (HEX0-HEX5) through memory-mapped FPGA registers, and show the
 * number of available parking spaces on HEX1 (tens) and HEX0 (ones).
 *
 * Register layout:
 * The six displays are split across two 32-bit FPGA registers.
 * Each display owns one 8-bit field, of which only the low
 * 7 bits drive segments:
 *
 *   HEX3_HEX0_BASE: HEX3 [30:24] | HEX2 [22:16] | HEX1 [14:8] | HEX0 [6:0]
 *   HEX5_HEX4_BASE:                               HEX5 [14:8] | HEX4 [6:0]
 *
 * Status: Implemented - Milestone Release 4
 */

#include <stdint.h>   // Fixed-width integer types (uint8_t, uint32_t).
#include <stdio.h>    // Standard I/O (not currently used by this module).

#include "hex_display.h"  // Public prototypes for this module.
#include "hal_api.h"      // hal_get_register(); also provides NULL via <stddef.h>.
#include "config.h"       // HEX register offsets and PARKING_CAPACITY.
#include "hal_api.h"      // Duplicate include; harmless because of the include guard.

/*
 * Seven-segment patterns for the decimal digits 0-9.
 *
 * Bit n of each pattern drives one segment:
 *   bit 0 = a (top),          bit 1 = b (top right),
 *   bit 2 = c (bottom right), bit 3 = d (bottom),
 *   bit 4 = e (bottom left),  bit 5 = f (top left),
 *   bit 6 = g (middle).
 *
 *        a
 *      f   b
 *        g
 *      e   c
 *        d
 *
 * The DE10-Standard segments are active-low: a 0 bit turns a
 * segment ON and a 1 bit turns it OFF. For example, 0x40
 * (binary 100 0000) lights every segment except g, forming "0".
 *
 * The array index equals the digit, so hex_patterns[7] is the
 * pattern for "7".
 */
static const uint8_t hex_patterns[10] = {
    0x40,  // 0: segments a b c d e f      (g off)
    0x79,  // 1: segments b c
    0x24,  // 2: segments a b d e g
    0x30,  // 3: segments a b c d g
    0x19,  // 4: segments b c f g
    0x12,  // 5: segments a c d f g
    0x02,  // 6: segments a c d e f g
    0x78,  // 7: segments a b c
    0x00,  // 8: all segments on
    0x10   // 9: segments a b c d f g
};

/*
 * Write a decimal digit to a selected HEX display.
 *
 * Only the selected display's segment bits are changed. The other
 * displays that share the same 32-bit register keep their current
 * values (read-modify-write).
 *
 * Parameters:
 *   display_index - HEX display index (0-5), where 0 is HEX0.
 *   digit         - Decimal digit to display (0-9).
 *
 * Returns:
 *    0 - Register write completed successfully.
 *   -1 - Invalid display index, invalid digit, or the HAL returned
 *        a NULL register pointer (e.g. HAL not initialized).
 *
 * Pseudocode:
 * 1. Validate the display index and digit.
 * 2. Select the FPGA register that contains the display.
 * 3. Calculate the display's bit offset within that register.
 * 4. Obtain the register pointer through the HAL.
 * 5. Validate the register pointer.
 * 6. Read the current register value.
 * 7. Clear the target display's segment bits.
 * 8. Shift the active-low digit pattern into position.
 * 9. Merge the pattern with the preserved register bits.
 * 10. Write the updated value to the FPGA register.
 * 11. Return success.
 */
int hex_display_write(uint8_t display_index, uint8_t digit)
{
    // Reject display indexes outside HEX0-HEX5.
    if (display_index > 5)
    {
        return -1;
    }

    // Reject values that are not a single decimal digit (0-9),
    // since hex_patterns only has entries for 0-9.
    if (digit > 9)
    {
        return -1;
    }

    // Offset of the FPGA register that contains the requested display.
    uint32_t register_offset;

    // HEX0-HEX3 live in the first register; HEX4-HEX5 live in the second.
    if (display_index <= 3U)
    {
        register_offset = HEX3_HEX0_BASE;
    }
    else
    {
        register_offset = HEX5_HEX4_BASE;
    }

    // Each display occupies an 8-bit field, so its starting bit is
    // 8 * (position within the register): 0, 8, 16 or 24.
    // Example: HEX1 -> 8, HEX4 -> 0, HEX5 -> 8.
    uint32_t shift = (display_index % 4U) * 8U;

    // Ask the HAL for a pointer to the selected memory-mapped register.
    // volatile ensures every read and write goes to the hardware.
    volatile uint32_t *hex_register = hal_get_register(register_offset);

    // The HAL returns NULL if it is not initialized or the offset is invalid.
    if (hex_register == NULL)
    {
        return -1;
    }


    // Read the current register contents so the other displays
    // sharing this register are preserved.
    uint32_t register_value = *hex_register;

    // Build a mask of the 7 segment bits (0x7F = 0111 1111)
    // belonging to the selected display.
    uint32_t mask = 0x7FU << shift;

    // Clear only the selected display's segment bits; all other bits are kept.
    register_value &= ~mask;

    // Look up the digit's segment pattern and shift it into the
    // selected display's bit position.
    uint32_t pattern = (uint32_t)hex_patterns[digit] << shift;

    // OR the new pattern into the cleared field.
    register_value |= pattern;

    // Write the updated value back to the FPGA register,
    // which updates the physical display.
    *hex_register = register_value;

    // Report successful completion of the register write.
    return 0;
}

/*
 * Display the number of available parking spaces
 * using two seven-segment HEX displays.
 *
 * HEX1 displays the tens digit.
 * HEX0 displays the ones digit.
 * Values below 10 are shown with a leading zero (e.g. 7 -> "07").
 *
 * Parameters:
 *   available - Number of available parking spaces
 *               (0 to PARKING_CAPACITY).
 *
 * Returns:
 *    0 - Both register writes completed successfully.
 *   -1 - Availability exceeds PARKING_CAPACITY, or a
 *        display write failed.
 *
 * Pseudocode:
 * 1. Validate availability against parking capacity.
 * 2. Extract the tens digit using integer division.
 * 3. Extract the ones digit using modulo.
 * 4. Write the tens digit to HEX1.
 * 5. Write the ones digit to HEX0.
 * 6. Return success or failure.
 */
int hex_display_available_spaces(uint32_t available)
{
    // Reject values larger than the lot's capacity; they cannot be valid.
    if (available > PARKING_CAPACITY)
    {
        return -1;
    }

    // Split the value into decimal digits.
    // Example: 10 -> tens = 1, ones = 0.
    uint8_t tens = (uint8_t)(available / 10U);
    uint8_t ones = (uint8_t)(available % 10U);

    // Display the tens digit on HEX1; stop if the write fails.
    if (hex_display_write(1, tens) != 0)
    {
        return -1;
    }

    // Display the ones digit on HEX0; stop if the write fails.
    if (hex_display_write(0, ones) != 0)
    {
        return -1;
    }

    // Both digits were written successfully.
    return 0;
}

void hex_clear(void)
{
    volatile uint32_t *hex3_hex0_register = 
        hal_get_register(HEX3_HEX0_BASE);

    volatile uint32_t *hex5_hex4_register = 
        hal_get_register(HEX5_HEX4_BASE);

    // Validate both register pointers.
    if (hex3_hex0_register == NULL ||
        hex5_hex4_register == NULL)
    {
        return;
    }

    // Turn off all seven segments on HEX0 through HEX3.
    *hex3_hex0_register = 0x7F7F7F7F;

    // Turn off all seven segments on HEX4 and HEX5.
    *hex5_hex4_register = 0x00007F7F;
}
