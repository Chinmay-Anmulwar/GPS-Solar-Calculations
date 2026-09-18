#include "gps.h"

#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "driver/uart.h"
#include "driver/gpio.h"

#include "minmea.h"

/*=========================================================
 *
 * UART CONFIGURATION
 *
 *========================================================*/

#define GPS_UART_PORT      UART_NUM_2

#define GPS_TX_PIN         GPIO_NUM_26
#define GPS_RX_PIN         GPIO_NUM_25

#define GPS_BAUD_RATE      9600
#define GPS_BUFFER_SIZE    1024

/*=========================================================
 *
 * PRIVATE VARIABLES
 *
 *========================================================*/

static gps_data_t gps_data = {0};

static SemaphoreHandle_t gps_mutex = NULL;

/*=========================================================
 *
 * PRIVATE FUNCTION
 *
 * NMEA SENTENCE PARSER
 *
 *========================================================*/

static void parse_sentence(const char *sentence)
{
    struct minmea_sentence_rmc rmc;
    struct minmea_sentence_gga gga;

    /*
     * Identify NMEA sentence type
     */
    enum minmea_sentence_id id =
        minmea_sentence_id(sentence, false);

    /*=====================================================
     * GGA SENTENCE
     *
     * Used for:
     * - Number of satellites
     *=====================================================*/

    if (id == MINMEA_SENTENCE_GGA)
    {
        if (minmea_parse_gga(&gga, sentence))
        {
            if (xSemaphoreTake(gps_mutex, portMAX_DELAY))
            {
                gps_data.satellites =
                    gga.satellites_tracked;

                xSemaphoreGive(gps_mutex);
            }
        }

        return;
    }

    /*=====================================================
     * RMC SENTENCE
     *
     * Used for:
     * - Fix validity
     * - Latitude
     * - Longitude
     * - Date
     * - UTC time
     *=====================================================*/

    if (id == MINMEA_SENTENCE_RMC)
    {
        if (!minmea_parse_rmc(&rmc, sentence))
        {
            return;
        }

        if (xSemaphoreTake(gps_mutex, portMAX_DELAY))
        {
            /* GPS fix validity */
            gps_data.fix_valid = rmc.valid;

            /* Latitude */
            gps_data.latitude =
                minmea_tocoord(&rmc.latitude);

            /* Longitude */
            gps_data.longitude =
                minmea_tocoord(&rmc.longitude);

            /* Date */
            gps_data.year =
                2000 + rmc.date.year;

            gps_data.month =
                rmc.date.month;

            gps_data.day =
                rmc.date.day;

            /* UTC time */
            gps_data.utc_hour =
                rmc.time.hours;

            gps_data.utc_minute =
                rmc.time.minutes;

            gps_data.utc_second =
                rmc.time.seconds;

            xSemaphoreGive(gps_mutex);
        }

        return;
    }
}

/*=========================================================
 *
 * GPS INITIALIZATION
 *
 *========================================================*/

void gps_init(void)
{
    /*
     * Create mutex for GPS data protection
     */
    if (gps_mutex == NULL)
    {
        gps_mutex = xSemaphoreCreateMutex();
    }

    /*=====================================================
     * UART CONFIGURATION
     *=====================================================*/

    uart_config_t uart_config =
    {
        .baud_rate = GPS_BAUD_RATE,

        .data_bits = UART_DATA_8_BITS,

        .parity = UART_PARITY_DISABLE,

        .stop_bits = UART_STOP_BITS_1,

        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,

        .source_clk = UART_SCLK_DEFAULT,
    };

    /*=====================================================
     * INSTALL UART DRIVER
     *=====================================================*/

    ESP_ERROR_CHECK(
        uart_driver_install(
            GPS_UART_PORT,
            GPS_BUFFER_SIZE * 2,
            0,
            0,
            NULL,
            0
        )
    );

    /*=====================================================
     * SET UART PARAMETERS
     *=====================================================*/

    ESP_ERROR_CHECK(
        uart_param_config(
            GPS_UART_PORT,
            &uart_config
        )
    );

    /*=====================================================
     * SET UART PINS
     *
     * ESP32 GPIO26 -> GPS RX
     * ESP32 GPIO25 <- GPS TX
     *
     * Actual required connection:
     *
     * GPS TX -> ESP32 GPIO25
     * GPS RX -> ESP32 GPIO26
     *=====================================================*/

    ESP_ERROR_CHECK(
        uart_set_pin(
            GPS_UART_PORT,
            GPS_TX_PIN,
            GPS_RX_PIN,
            UART_PIN_NO_CHANGE,
            UART_PIN_NO_CHANGE
        )
    );

    /* Clear old UART data */
    uart_flush(GPS_UART_PORT);
}

/*=========================================================
 *
 * GPS BACKGROUND TASK
 *
 *=========================================================*/

void gps_task(void *pvParameters)
{
    uint8_t rx_buffer[128];

    char line[128];

    int line_index = 0;

    while (1)
    {
        /*
         * Read bytes from GPS UART
         */
        int len = uart_read_bytes(
            GPS_UART_PORT,
            rx_buffer,
            sizeof(rx_buffer),
            pdMS_TO_TICKS(1000)
        );

        if (len > 0)
        {
            for (int i = 0; i < len; i++)
            {
                char c = (char)rx_buffer[i];

                /*=========================================
                 * End of NMEA sentence
                 *=========================================*/

                if (c == '\n')
                {
                    line[line_index] = '\0';

                    /*
                     * Send complete NMEA sentence
                     * to parser
                     */
                    if (line_index > 0)
                    {
                        parse_sentence(line);
                    }

                    /*
                     * Start receiving next sentence
                     */
                    line_index = 0;
                }

                /*=========================================
                 * Ignore carriage return
                 *=========================================*/

                else if (c != '\r')
                {
                    /*
                     * Store character in line buffer
                     */
                    if (line_index < sizeof(line) - 1)
                    {
                        line[line_index++] = c;
                    }

                    /*
                     * Prevent buffer overflow
                     */
                    else
                    {
                        line_index = 0;
                    }
                }
            }
        }
    }
}

/*=========================================================
 *
 * GET CURRENT GPS DATA
 *
 *=========================================================*/

void gps_get_data(gps_data_t *data)
{
    if (data == NULL)
    {
        return;
    }

    if (gps_mutex == NULL)
    {
        return;
    }

    if (xSemaphoreTake(gps_mutex, portMAX_DELAY))
    {
        /*
         * Copy latest GPS information
         */
        *data = gps_data;

        xSemaphoreGive(gps_mutex);
    }
} 