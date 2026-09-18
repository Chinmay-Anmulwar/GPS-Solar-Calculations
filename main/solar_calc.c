#include "solar_calc.h"
#include <math.h>

#define PI 3.14159265358979323846

#define IST_STANDARD_MERIDIAN 82.5

/*---------------------------------------------------------*/
/*                     Utility Functions                    */
/*---------------------------------------------------------*/

static int is_leap_year(int year)
{
    if ((year % 400) == 0)
        return 1;

    if ((year % 100) == 0)
        return 0;

    if ((year % 4) == 0)
        return 1;

    return 0;
}

double deg_to_rad(double degree)
{
    return degree * PI / 180.0;
}

double rad_to_deg(double radian)
{
    return radian * 180.0 / PI;
}

/*---------------------------------------------------------*/
/*                  Day Number Calculation                  */
/*---------------------------------------------------------*/

int solar_day_number(int year, int month, int day)
{
    static const int month_days[] =
    {
        0,
        31,
        59,
        90,
        120,
        151,
        181,
        212,
        243,
        273,
        304,
        334
    };

    int n = month_days[month - 1] + day;

    if (month > 2 && is_leap_year(year))
        n++;

    return n;
}

/*---------------------------------------------------------*/
/*               Complete Solar Calculation                */
/*---------------------------------------------------------*/

void solar_calculate(solar_data_t *s)
{
    /* Day Number */

    s->day_number =
        solar_day_number(
            s->year,
            s->month,
            s->day);

    /*--------------------------------------*/
    /* UTC -> IST                           */
    /*--------------------------------------*/

    int ist_hour   = s->utc_hour + 5;
    int ist_minute = s->utc_minute + 30;
    int ist_second = s->utc_second;

    if (ist_minute >= 60)
    {
        ist_minute -= 60;
        ist_hour++;
    }

    if (ist_hour >= 24)
    {
        ist_hour -= 24;
    }

    /* Decimal IST */

    double ist_time =
            ist_hour
            + ist_minute / 60.0
            + ist_second / 3600.0;

    /*--------------------------------------*/
    /* Declination                          */
    /*--------------------------------------*/

    s->declination =
        23.45 *
        sin(
            deg_to_rad(
                0.9863 *
                (284 + s->day_number)));

    /*--------------------------------------*/
    /* Equation of Time                     */
    /*--------------------------------------*/

    double B =
        (360.0 / 365.0) *
        (s->day_number - 81);

    s->equation_of_time =
          9.87 * sin(deg_to_rad(2 * B))
        - 7.53 * cos(deg_to_rad(B))
        - 1.50 * sin(deg_to_rad(B));

    /*--------------------------------------*/
    /* Time Correction                      */
    /*--------------------------------------*/

    s->time_correction =
        4.0 *
        (s->longitude - IST_STANDARD_MERIDIAN)
        +
        s->equation_of_time;

    /*--------------------------------------*/
    /* Local Solar Time                     */
    /*--------------------------------------*/

    s->local_solar_time =
        ist_time +
        s->time_correction / 60.0;

            /*--------------------------------------*/
    /* Hour Angle                           */
    /*--------------------------------------*/

    s->hour_angle =
        15.0 *
        (s->local_solar_time - 12.0);

    /*--------------------------------------*/
    /* Latitude / Declination / HA          */
    /*--------------------------------------*/

    double latitude =
        deg_to_rad(s->latitude);

    double declination =
        deg_to_rad(s->declination);

    double hour_angle =
        deg_to_rad(s->hour_angle);

    /*--------------------------------------*/
    /* Solar Elevation                      */
    /*--------------------------------------*/

    double sin_elevation =
        sin(latitude) * sin(declination)
        +
        cos(latitude) * cos(declination) * cos(hour_angle);

    if (sin_elevation > 1.0)
        sin_elevation = 1.0;

    if (sin_elevation < -1.0)
        sin_elevation = -1.0;

    s->elevation_angle =
        rad_to_deg(
            asin(sin_elevation));

    /*--------------------------------------*/
    /* Zenith Angle                         */
    /*--------------------------------------*/

    s->zenith_angle =
        90.0 - s->elevation_angle;

    /*--------------------------------------*/
    /* Solar Azimuth                        */
    /*--------------------------------------*/

    double y = sin(hour_angle);

double x =
    cos(hour_angle) * sin(latitude)
    -
    tan(declination) * cos(latitude);

double azimuth =
    rad_to_deg(atan2(y, x));

azimuth += 180.0;

if (azimuth < 0.0)
    azimuth += 360.0;

if (azimuth >= 360.0)
    azimuth -= 360.0;

s->azimuth_angle = azimuth;
        
}