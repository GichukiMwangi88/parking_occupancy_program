/*
 * Write a decimal digit to a selected HEX display.
 *
 * Parameters:
 *   display_index - HEX display index (0-5).
 *   digit         - Decimal digit to display (0-9).
 *
 * Returns:
 *    0 - Register write completed successfully.
 *   -1 - Invalid argument or register pointer.
 *
 * Pseudocode:
 * 1. Validate the display index and digit.
 * 2. Select the appropriate FPGA register.
 * 3. Calculate the display bit offset.
 * 4. Obtain the register pointer through the HAL.
 * 5. Validate the register pointer.
 * 6. Read the current register value.
 * 7. Clear the target display's segment bits.
 * 8. Shift the active-low digit pattern into position.
 * 9. Merge the pattern with the preserved register bits.
 * 10. Write the updated value to the FPGA register.
 * 11. Return success.
 */
#include <stdint.h>
#include <stdio.h>

#include "hex_display.h"
#include "hal_api.h"
#include "config.h"
#include "hal_api.h"

/* Active-low seven-segment patterns for decimal digits 0-9. */
static const uint8_t hex_patterns[10] = {
    0x40,  // 0
    0x79,  // 1
    0x24,  // 2
    0x30,  // 3
    0x19,  // 4
    0x12,  // 5
    0x02,  // 6
    0x78,  // 7
    0x00,  // 8
    0x10   // 9
};

/**
 * Simulates writing a digit to a HEX display.
 *
 * This stub does not access FPGA hardware.
 * Instead, it prints the requested digit
 * and display index to the terminal.
 *
 * Parameter display_index HEX display number (0-5).
 * Parameter digit Decimal digit to display (0-9).
 *
 * Return 0 on simulated success.
 *        -1 for invalid arguments.
 *
 * Pseudocode:
 * 1. Validate display index.
 * 2. Validate the requested digit.
 * 3. Print the simulated display output.
 * 4. Return simulated success.
 *
 * TODO:
 * Replace terminal output with active-low
 * seven-segment encoding and FPGA register writes.
 */
int hex_display_write(uint8_t display_index, uint8_t digit)
{
    // Validate the requested display.
    if (display_index > 5)
    {
        return -1;
    }

    // Validate decimal digit.
    if (digit > 9)
    {
        return -1;
    }

    // Select the FPGA register containing the requested HEX display.
    uint32_t register_offset;

    if (display_index <= 3U)
    {
        register_offset = HEX3_HEX0_BASE;
    }
    else
    {
        register_offset = HEX5_HEX4_BASE;
    }

    // Calculate the bit offset of the display within its register.
    uint32_t shift = (display_index % 4U) * 8U;

    // Obtain a pointer to the selected FPGA register.
    volatile uint32_t *hex_register = hal_get_register(register_offset);

    // Reject an invalid FPGA register pointer.
    if (hex_register == NULL)
    {
        return -1;
    }


    // Read the current register contents to preserve other HEX displays.
    uint32_t register_value = *hex_register;

    // Create a mask targeting the selected display's segment bits.
    uint32_t mask = 0x7FU << shift;

    // Clear the target display's segment bits while preserving other displays.
    register_value &= ~mask;

    // Retrieve and position the digit pattern.
    uint32_t pattern = (uint32_t)hex_patterns[digit] << shift;

    // Insert the new digit pattern while preserving other displays.
    register_value |= pattern;

    // Write the updated value to the register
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
 *
 * Parameters:
 *   available - Number of available parking spaces.
 *
 * Returns:
 *    0 - Both register writes completed successfully.
 *   -1 - Invalid availability or display write failure.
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
    // Reject invalid availability values.
    if (available > PARKING_CAPACITY)
    {
        return -1;
    }

    // Extract the tens and ones digits.
    uint8_t tens = (uint8_t)(available / 10U);
    uint8_t ones = (uint8_t)(available % 10U);

    // Display the tens digit on HEX1.
    if (hex_display_write(1, tens) != 0)
    {
        return -1;
    }

    // Display the tens digit on HEX0.
    if (hex_display_write(0, ones) != 0)
    {
        return -1;
    }

    return 0;
}