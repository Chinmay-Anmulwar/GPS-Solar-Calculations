#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "gps.h"
#include "solar_calc.h"


void app_main(void)
{
    // Initialize GPS
    gps_init();

    // Start GPS background parser
    xTaskCreate(
        gps_task,
        "gps_background_task",
        4096,
        NULL,
        5,
        NULL
    );

    gps_data_t current_gps;
    solar_data_t solar = {0};

    while (1)
    {
        // Get latest GPS data
        gps_get_data(&current_gps);

        if (current_gps.fix_valid)
        {
            // Copy GPS data
            solar.latitude  = current_gps.latitude;
            solar.longitude = current_gps.longitude;

            solar.year  = current_gps.year;
            solar.month = current_gps.month;
            solar.day   = current_gps.day;

            solar.utc_hour   = current_gps.utc_hour;
            solar.utc_minute = current_gps.utc_minute;
            solar.utc_second = current_gps.utc_second;

            // Calculate solar position
            solar_calculate(&solar);

            // UTC → IST
            int ist_h = current_gps.utc_hour + 5;
            int ist_m = current_gps.utc_minute + 30;

            if (ist_m >= 60)
            {
                ist_h++;
                ist_m -= 60;
            }

            if (ist_h >= 24)
            {
                ist_h -= 24;
            }

            // Clear terminal
            printf("\033[2J\033[H");

            // =====================================================
            // ONLY OUTPUT
            // =====================================================

            printf("=====================================================\n");
            printf("              GPS + SOLAR CALCULATIONS\n");
            printf("=====================================================\n");

            printf(
                "GPS Fix              : %s\n",
                current_gps.fix_valid ? "VALID" : "INVALID"
            );

            printf(
                "Tracked Satellites   : %d\n",
                current_gps.satellites
            );

            printf("-----------------------------------------------------\n");

            printf(
                "Position Coordinates : Latitude: %.6f, Longitude: %.6f\n",
                solar.latitude,
                solar.longitude
            );

            printf(
                "Date Configuration   : %02d/%02d/%04d\n",
                solar.day,
                solar.month,
                solar.year
            );

            printf(
                "Internal Clock Time  : UTC: %02d:%02d:%02d | IST: %02d:%02d:%02d\n",
                current_gps.utc_hour,
                current_gps.utc_minute,
                current_gps.utc_second,
                ist_h,
                ist_m,
                current_gps.utc_second
            );

            printf("-----------------------------------------------------\n");

            printf(
                "Day Number           : %d\n",
                solar.day_number
            );

            printf(
                "Hour Angle           : %.4f deg\n",
                solar.hour_angle
            );

            printf(
                "Solar Declination    : %.4f deg\n",
                solar.declination
            );

            printf(
                "Local Solar Time     : %.4f hours\n",
                solar.local_solar_time
            );

            printf(
                "Calculated Elevation : %.4f deg\n",
                solar.elevation_angle
            );

            printf(
                "Calculated Azimuth   : %.4f deg\n",
                solar.azimuth_angle
            );

            printf("=====================================================\n");
        }

        // Wait 60 seconds before the NEXT calculation
        vTaskDelay(pdMS_TO_TICKS(60000));
    }
}