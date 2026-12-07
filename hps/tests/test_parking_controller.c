
/*
 * Robert Mwangi
 * SWE-350
 * December 3, 2026
 * Parking Occupancy Management System
 *
 * File: test_parking_controller.c
 *
 * Purpose:
 * Verify the available-space calculation for every
 * valid occupancy value.
 *
 * Test Case: TC-15 / R4-03
 */

#include <stdio.h>
#include <stdint.h>
#include <assert.h>

#include "parking_controller.h"
#include "config.h"

/*
 * Verify available parking spaces across the
 * entire supported occupancy range.
 *
 * Returns:
 *   0 - All assertions passed.
 */
int main(void)
{
    // Initialize the parking controller.
    parking_init();

    printf("TC-15: Available-space calculation\n");
    printf("----------------------------------\n");

    // Test every valid occupancy value.
    for (uint32_t n = 0; n <= PARKING_CAPACITY; n++)
    {
        // Calculate the expected availability.
        uint32_t expected = PARKING_CAPACITY - n;

        // Retrieve actual occupancy and availability.
        uint32_t occupancy = parking_get_occupancy();
        uint32_t actual = parking_get_available_spaces();

        // Verify occupancy and available-space calculation.
        assert(occupancy == n);
        assert(actual == expected);
        assert(actual <= PARKING_CAPACITY);

        // Report the successful test iteration.
        printf("Occupancy: %u | Expected: %u | Actual: %u | PASS\n",
               (unsigned int)occupancy,
               (unsigned int)expected,
               (unsigned int)actual);

        // Simulate another vehicle entering if space remains.
        if (n < PARKING_CAPACITY)
        {
            int result = parking_vehicle_entry();
            assert(result == 0);
        }
    }

    printf("----------------------------------\n");
    printf("TC-15 PASSED: All availability checks passed.\n");

    return 0;
}
