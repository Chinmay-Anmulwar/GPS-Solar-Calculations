#ifndef GPS_H
#define GPS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include "freertos/FreeRTOS.h"

/*=========================================================
 *
 * GPS DATA STRUCTURE
 *
 *========================================================*/

typedef struct
{
    /* GPS Position */
    double latitude;
    double longitude;

    /* GPS Date */
    int year;
    int month;
    int day;

    /* GPS UTC Time */
    int utc_hour;
    int utc_minute;
    int utc_second;

    /* GPS Status */
    int satellites;
    bool fix_valid;

} gps_data_t;

/*=========================================================
 *
 * PUBLIC FUNCTIONS
 *
 *========================================================*/

/* Initialize GPS UART */
void gps_init(void);

/* Background GPS Task */
void gps_task(void *pvParameters);

/* Copy latest GPS data */
void gps_get_data(gps_data_t *data);

#ifdef __cplusplus
}
#endif

#endif