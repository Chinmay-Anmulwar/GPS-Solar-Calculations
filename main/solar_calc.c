#include "solar_calc.h"

#include <math.h>

#define DEG_TO_RAD 0.01745329251994329577
#define RAD_TO_DEG 57.2957795130823208768

static bool is_leap_year(int year)
{
    return (year % 400 == 0) || ((year % 4 == 0) && (year % 100 != 0));
}

static bool valid_date(int year, int month, int day)
{
    static const int month_lengths[] =
        {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1)
    {
        return false;
    }

    int max_day = month_lengths[month - 1];
    if (month == 2 && is_leap_year(year))
    {
        max_day++;
    }
    return day <= max_day;
}

double deg_to_rad(double degree)
{
    return degree * DEG_TO_RAD;
}

double rad_to_deg(double radian)
{
    return radian * RAD_TO_DEG;
}

int solar_day_number(int year, int month, int day)
{
    static const int month_days[] =
        {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};

    if (!valid_date(year, month, day))
    {
        return 0;
    }

    int day_number = month_days[month - 1] + day;
    if (month > 2 && is_leap_year(year))
    {
        day_number++;
    }
    return day_number;
}

static void invalidate_results(solar_data_t *solar)
{
    solar->valid = false;
    solar->day_number = 0;
    solar->fractional_hour = NAN;
    solar->declination = NAN;
    solar->equation_of_time = NAN;
    solar->time_correction = NAN;
    solar->local_solar_time = NAN;
    solar->hour_angle = NAN;
    solar->zenith_angle = NAN;
    solar->elevation_angle = NAN;
    solar->azimuth_angle = NAN;
}

/* Compact Meeus-based apparent solar longitude/obliquity method, as used in
 * NOAA's solar-position calculation details. Inputs are UTC and east-positive
 * longitude. The returned elevation is geometric (no refraction). */
bool solar_calculate(solar_data_t *solar)
{
    if (solar == NULL)
    {
        return false;
    }

    invalidate_results(solar);
    if (!isfinite(solar->latitude) || !isfinite(solar->longitude) ||
        solar->latitude < -90.0 || solar->latitude > 90.0 ||
        solar->longitude < -180.0 || solar->longitude > 180.0 ||
        !valid_date(solar->year, solar->month, solar->day) ||
        solar->utc_hour < 0 || solar->utc_hour > 23 ||
        solar->utc_minute < 0 || solar->utc_minute > 59 ||
        solar->utc_second < 0 || solar->utc_second > 59)
    {
        return false;
    }

    const int day_number = solar_day_number(solar->year, solar->month, solar->day);
    const double utc_hour = solar->utc_hour + solar->utc_minute / 60.0 +
                            solar->utc_second / 3600.0;
    int year = solar->year;
    int month = solar->month;
    if (month <= 2)
    {
        year--;
        month += 12;
    }
    const int century = year / 100;
    const int gregorian_correction = 2 - century + century / 4;
    const double julian_day = floor(365.25 * (year + 4716)) +
        floor(30.6001 * (month + 1)) + solar->day + gregorian_correction -
        1524.5 + utc_hour / 24.0;
    const double julian_century = (julian_day - 2451545.0) / 36525.0;
    double mean_longitude = fmod(
        280.46646 + julian_century *
            (36000.76983 + julian_century * 0.0003032), 360.0);
    if (mean_longitude < 0.0)
    {
        mean_longitude += 360.0;
    }
    const double mean_anomaly =
        (357.52911 + julian_century *
            (35999.05029 - 0.0001537 * julian_century)) * DEG_TO_RAD;
    const double equation_of_center =
        sin(mean_anomaly) *
            (1.914602 - julian_century *
                (0.004817 + 0.000014 * julian_century)) +
        sin(2.0 * mean_anomaly) * (0.019993 - 0.000101 * julian_century) +
        sin(3.0 * mean_anomaly) * 0.000289;
    const double omega = (125.04 - 1934.136 * julian_century) * DEG_TO_RAD;
    double apparent_longitude = mean_longitude + equation_of_center -
        0.00569 - 0.00478 * sin(omega);
    apparent_longitude = fmod(apparent_longitude, 360.0);
    if (apparent_longitude < 0.0)
    {
        apparent_longitude += 360.0;
    }

    const double mean_obliquity = 23.0 +
        (26.0 + (21.448 - julian_century *
            (46.815 + julian_century *
                (0.00059 - julian_century * 0.001813))) / 60.0) / 60.0;
    const double true_obliquity = mean_obliquity + 0.00256 * cos(omega);
    const double apparent_longitude_rad = apparent_longitude * DEG_TO_RAD;
    const double obliquity_rad = true_obliquity * DEG_TO_RAD;
    const double right_ascension = atan2(
        cos(obliquity_rad) * sin(apparent_longitude_rad),
        cos(apparent_longitude_rad)) * RAD_TO_DEG;
    const double declination_rad = asin(
        sin(obliquity_rad) * sin(apparent_longitude_rad));
    const double declination = declination_rad * RAD_TO_DEG;

    double equation_of_time_degrees = mean_longitude - 0.0057183 -
        right_ascension - 0.00478 * sin(omega) * cos(obliquity_rad);
    equation_of_time_degrees = fmod(equation_of_time_degrees + 180.0, 360.0);
    if (equation_of_time_degrees < 0.0)
    {
        equation_of_time_degrees += 360.0;
    }
    equation_of_time_degrees -= 180.0;
    const double equation_of_time = 4.0 * equation_of_time_degrees;

    /* UTC is used directly; longitude contributes four minutes per degree. */
    const double time_correction = equation_of_time + 4.0 * solar->longitude;
    double true_solar_minutes = solar->utc_hour * 60.0 + solar->utc_minute +
                                solar->utc_second / 60.0 + time_correction;
    true_solar_minutes = fmod(true_solar_minutes, 1440.0);
    if (true_solar_minutes < 0.0)
    {
        true_solar_minutes += 1440.0;
    }

    const double local_solar_time = true_solar_minutes / 60.0;
    const double hour_angle = true_solar_minutes / 4.0 - 180.0;
    const double latitude_rad = solar->latitude * DEG_TO_RAD;
    const double hour_angle_rad = hour_angle * DEG_TO_RAD;
    const double sin_elevation =
        sin(latitude_rad) * sin(declination_rad) +
        cos(latitude_rad) * cos(declination_rad) * cos(hour_angle_rad);
    const double bounded_sin_elevation =
        fmax(-1.0, fmin(1.0, sin_elevation));
    const double elevation = asin(bounded_sin_elevation) * RAD_TO_DEG;
    const double zenith = 90.0 - elevation;

    /* atan2 form yields geographic azimuth clockwise from true north. */
    double azimuth = atan2(
        sin(hour_angle_rad),
        cos(hour_angle_rad) * sin(latitude_rad) -
            tan(declination_rad) * cos(latitude_rad)) * RAD_TO_DEG + 180.0;
    azimuth = fmod(azimuth, 360.0);
    if (azimuth < 0.0)
    {
        azimuth += 360.0;
    }

    if (!isfinite(julian_day) || !isfinite(julian_century) ||
        !isfinite(mean_longitude) || !isfinite(mean_anomaly) ||
        !isfinite(equation_of_center) || !isfinite(right_ascension) ||
        !isfinite(equation_of_time) ||
        !isfinite(declination) || !isfinite(time_correction) ||
        !isfinite(local_solar_time) || !isfinite(hour_angle) ||
        !isfinite(zenith) || !isfinite(elevation) || !isfinite(azimuth) ||
        zenith < 0.0 || zenith > 180.0 || elevation < -90.0 || elevation > 90.0 ||
        azimuth < 0.0 || azimuth >= 360.0)
    {
        return false;
    }

    solar->day_number = day_number;
    solar->fractional_hour = utc_hour;
    solar->declination = declination;
    solar->equation_of_time = equation_of_time;
    solar->time_correction = time_correction;
    solar->local_solar_time = local_solar_time;
    solar->hour_angle = hour_angle;
    solar->zenith_angle = zenith;
    solar->elevation_angle = elevation;
    solar->azimuth_angle = azimuth;
    solar->valid = true;
    return true;
}
