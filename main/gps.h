
#ifndef GPS_H
#define GPS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    GPS_STATUS_UART_UNAVAILABLE = 0,
    GPS_STATUS_NO_NMEA,
    GPS_STATUS_WAITING_FOR_FIX,
    GPS_STATUS_FIX_ACQUIRED,
    GPS_STATUS_FIX_VALID,
    GPS_STATUS_FIX_LOST,
    GPS_STATUS_COMMUNICATION_LOST,
    GPS_STATUS_COMMUNICATION_RESTORED
} gps_status_t;

typedef struct
{
    double latitude;
    double longitude;

    int year;
    int month;
    int day;

    int utc_hour;
    int utc_minute;
    int utc_second;

    int satellites;
    int fix_quality;
    float hdop;
    bool hdop_valid;
    bool hdop_fresh;

    uint32_t startup_elapsed_seconds;

    bool fix_valid;
    bool data_fresh;
    bool communication_active;
    bool nmea_active;

    gps_status_t status;

    uint32_t valid_rmc_count;
    uint32_t valid_gga_count;
    uint32_t nmea_sentence_count;
    uint32_t checksum_error_count;
    uint32_t malformed_sentence_count;
    uint32_t uart_recovery_count;

} gps_data_t;

bool gps_init(void);
void gps_task(void *pvParameters);
void gps_get_data(gps_data_t *data);

#ifdef __cplusplus
}
#endif

#endif
