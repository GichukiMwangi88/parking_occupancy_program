
/*
 * Robert Mwangi
 * SWE-350
 * December 3, 2026
 * Parking Occupancy Management System
 *
 * File: hex_display.h
 *
 * Purpose:
 * Declare public interfaces for controlling the
 * DE10-Standard seven-segment HEX displays.
 *
 * Status: Implemented - Milestone Release 4
 */

#ifndef HEX_DISPLAY_H
#define HEX_DISPLAY_H

#include <stdint.h>

/*
 * Write a decimal digit to a selected HEX display.
 *
 * Parameters:
 *   display_index - HEX display index (0-5).
 *   digit         - Decimal digit (0-9).
 *
 * Returns:
 *    0 - Register write completed successfully.
 *   -1 - Invalid argument or register pointer.
 */
int hex_display_write(uint8_t display_index, uint8_t digit);

/*
 * Display available parking spaces on HEX1 and HEX0.
 *
 * HEX1 represents the tens digit.
 * HEX0 represents the ones digit.
 *
 * Parameters:
 *   available - Number of available parking spaces.
 *
 * Returns:
 *    0 - Both register writes completed successfully.
 *   -1 - Invalid availability or display write failure.
 */
int hex_display_available_spaces(uint32_t available);

/**
 * Function to clear all HEX displays
 */
void hex_clear(void);

#endif /* HEX_DISPLAY_H */
