#ifndef SOLAR_CALC_H
#define SOLAR_CALC_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/*=========================================================
 * Solar Data Structure
 *========================================================*/

typedef struct
{
    /*-----------------------------------------------------
     * GPS Inputs
     *----------------------------------------------------*/
    double latitude;
    double longitude;

    int year;
    int month;
    int day;

    int utc_hour;
    int utc_minute;
    int utc_second;

    /*-----------------------------------------------------
     * Intermediate Parameters
     *----------------------------------------------------*/

    int day_number;

    double fractional_hour;

    double declination;

    double equation_of_time;

    double time_correction;

    double local_solar_time;

    double hour_angle;

    double zenith_angle;

    /*-----------------------------------------------------
     * Final Solar Angles
     *----------------------------------------------------*/

    double elevation_angle;

    double azimuth_angle;

    bool valid;

} solar_data_t;


/*=========================================================
 * Main Solar Calculation Function
 *========================================================*/

bool solar_calculate(solar_data_t *solar);


/*=========================================================
 * Utility Functions
 *========================================================*/

int solar_day_number(
    int year,
    int month,
    int day);

double deg_to_rad(
    double degree);

double rad_to_deg(
    double radian);

#ifdef __cplusplus
}
#endif

#endif /* SOLAR_CALC_H */
