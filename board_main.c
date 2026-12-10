#ifdef BOARD
#include <libpynq.h>
#include <stdio.h>
#include <stdint.h>
#include <signal.h>
#include <time.h>
#include "algorithm.h"

// ================= CORRECTED PINS =================

#define HEART_RX_PIN IO_AR0
#define CRY_RX_PIN IO_AR1
#define MOTOR_TX_PIN IO_AR2

#define HEART_UART UART0
#define CRY_UART UART1
#define MOTOR_UART UART0

#define TIMEOUT_S 3.0
#define KEEPALIVE_S 1.0
#define TICK_MS 10
#define ALGO_TICK_S 0.1      // algo_step must be called every 100 ms

#define ENABLE_LCD 1
#define DEBUG_RAW 1

volatile sig_atomic_t running = 1;

// ================= STOP PROGRAM =================

void stopProgram(int sig)
{
    (void)sig;
    running = 0;
}

// ================= TIME FUNCTION =================

double clock_s(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (double)ts.tv_sec +
           (double)ts.tv_nsec / 1e9;
}

// ================= UART READER =================

typedef struct
{
    int value;
    int digits;
    int invalid;

    unsigned long bytes;
    unsigned long messages;
    unsigned long errors;

} UARTReader;

// ================= RECEIVE UART NUMBER =================

int receiveNumber(int uart,
                  UARTReader *reader,
                  int *result,
                  int maximum)
{
    int received = 0;

    for (int i = 0;
         i < 128 && uart_has_data(uart);
         i++)
    {
        uint8_t c = uart_recv(uart);

        reader->bytes++;

        // Debug incoming crying bytes

        if (DEBUG_RAW && uart == CRY_UART)
        {
            printf("CRY RX BYTE: 0x%02X\n",
                   (unsigned int)c);
        }

        // Receive numerical characters

        if (c >= '0' && c <= '9')
        {
            if (reader->digits < 3)
            {
                reader->value =
                    reader->value * 10 + (c - '0');

                reader->digits++;
            }
            else
            {
                reader->invalid = 1;
            }
        }

        // Complete message

        else if (c == '\n')
        {
            if (!reader->invalid &&
                reader->digits > 0 &&
                reader->value <= maximum)
            {
                *result = reader->value;

                received = 1;

                reader->messages++;
            }
            else
            {
                reader->errors++;
            }

            reader->value = 0;
            reader->digits = 0;
            reader->invalid = 0;
        }

        else if (c != '\r')
        {
            reader->invalid = 1;
        }
    }

    return received;
}

// ================= REGION LIMIT =================

int limitRegion(int region)
{
    if (region < 1)
        return 1;

    if (region > 5)
        return 5;

    return region;
}

// ================= DECISION ALGORITHM =================


// ================= TRANSMIT TO MOTOR =================

void sendCommands(int frequency, int amplitude)
{
    frequency = limitRegion(frequency);
    amplitude = limitRegion(amplitude);
    char message[16];

    // Message format: F,A\n

    snprintf(message, sizeof(message),
             "%d,%d\n", frequency, amplitude);

    for (int i = 0; message[i] != '\0'; i++)
    {
        uart_send(MOTOR_UART,
                  (uint8_t)message[i]);
    }

    printf("MOTOR TX: %d,%d\n",
           frequency, amplitude);

    fflush(stdout);
}

// ================= LCD GUI =================

void updateDisplay(display_t *display,
                   FontxFile *font,
                   int bpm,
                   int crying,
                   int frequency,
                   int amplitude,
                   int heartAvailable,
                   int cryAvailable)
{
    char text[32];

    displayDrawFillRect(display,
        5, 40, 230, 215, RGB_BLACK);

    // Heartbeat

    if (heartAvailable)
    {
        snprintf(text, sizeof(text),
                 "BPM: %d", bpm);
    }
    else
    {
        snprintf(text, sizeof(text),
                 "BPM: NO DATA");
    }

    displayDrawString(display, font, 10, 60,
        (uint8_t *)text, RGB_RED);

    // Crying

    if (cryAvailable)
    {
        snprintf(text, sizeof(text),
                 "Crying: %d%%", crying);
    }
    else
    {
        snprintf(text, sizeof(text),
                 "Crying: NO DATA");
    }

    displayDrawString(display, font, 10, 90,
        (uint8_t *)text, RGB_YELLOW);

    // Amplitude

    snprintf(text, sizeof(text),
             "Amplitude: %d", amplitude);

    displayDrawString(display, font, 10, 125,
        (uint8_t *)text, RGB_WHITE);

    // Frequency

    snprintf(text, sizeof(text),
             "Frequency: %d", frequency);

    displayDrawString(display, font, 10, 155,
        (uint8_t *)text, RGB_WHITE);

    // UART status

    if (heartAvailable && cryAvailable)
    {
        snprintf(text, sizeof(text),
                 "TX: %d,%d", frequency, amplitude);

        displayDrawString(display, font, 10, 195,
            (uint8_t *)text, RGB_GREEN);
    }
    else
    {
        displayDrawString(display, font, 10, 195,
            (uint8_t *)"WAITING FOR DATA", RGB_YELLOW);
    }
}

// ================= MAIN =================

int main(void)
{
    signal(SIGINT, stopProgram);

    pynq_init();

    // Initialise both UART channels

    uart_init(UART0);
    uart_init(UART1);

    // ================= LCD INITIALISATION =================

    display_t display;
    FontxFile font[2];

    if (ENABLE_LCD)
    {
        display_init(&display);

        InitFontx(font,
            "../../fonts/ILGH16XB.FNT", "");

        displaySetFontDirection(
            &display, TEXT_DIRECTION0);

        displayFillScreen(&display, RGB_BLACK);

        displayDrawString(&display, font, 10, 25,
            (uint8_t *)"DECISION MAKING", RGB_BLUE);
    }

    // ================= CORRECTED CONNECTIONS =================

    // Heartbeat AR0 -> Decision AR0

    switchbox_set_pin(HEART_RX_PIN,
                      SWB_UART0_RX);

    // Crying AR0 -> Decision AR1

    switchbox_set_pin(CRY_RX_PIN,
                      SWB_UART1_RX);

    // Decision AR2 -> Motor AR0

    switchbox_set_pin(MOTOR_TX_PIN,
                      SWB_UART0_TX);

    // Reset UART buffers once at startup

    uart_reset_fifos(UART0);
    uart_reset_fifos(UART1);

    // ================= VARIABLES =================

    UARTReader heartReader = {0};
    UARTReader cryReader = {0};

    int bpm = 0;
    int crying = 0;

    int frequency = 0;
    int amplitude = 0;

    int lastFrequency = 0;
    int lastAmplitude = 0;

    int heartAvailable = 0;
    int cryAvailable = 0;

    int value = 0;

    double lastHeartTime = 0.0;
    double lastCryTime = 0.0;

    double lastSendTime = -100.0;
    double lastPrintTime = -100.0;

    double startTime = clock_s();     // the algorithm counts time from 0
    double lastAlgoTime = -100.0;
    algo_init();                      // start at F5,A5

    printf("\n============================\n");
    printf("DECISION MAKING RUNNING\n");
    printf("============================\n");

    printf("Heartbeat RX: AR0 / UART0\n");
    printf("Crying RX: AR1 / UART1\n");
    printf("Motor TX: AR2 / UART0\n");

    printf("============================\n\n");

    fflush(stdout);

    // ================= MAIN LOOP =================

    while (running)
    {
        double now = clock_s();

        // 1. Receive Heartbeat through AR0

        if (receiveNumber(HEART_UART,
                          &heartReader,
                          &value,
                          999))
        {
            bpm = value;

            lastHeartTime = now;

            heartAvailable = 1;

            printf("HEARTBEAT RX: %d BPM\n", bpm);
        }

        // 2. Receive Crying through AR1

        if (receiveNumber(CRY_UART,
                          &cryReader,
                          &value,
                          100))
        {
            crying = value;

            lastCryTime = now;

            cryAvailable = 1;

            printf("CRYING RX: %d%%\n", crying);
        }

        // 3. Heartbeat timeout

        if (heartAvailable &&
            now - lastHeartTime > TIMEOUT_S)
        {
            heartAvailable = 0;
            bpm = 0;

            printf("Heartbeat connection lost\n");
        }

        // 4. Crying timeout

        if (cryAvailable &&
            now - lastCryTime > TIMEOUT_S)
        {
            cryAvailable = 0;
            crying = 0;

            printf("Crying connection lost\n");
        }

        // 5. Calculate commands using both inputs

        if (heartAvailable && cryAvailable)
        {
            if (now - lastAlgoTime >= ALGO_TICK_S)
            {
                algo_step((float)bpm, (float)crying,
                (float)(now - startTime),
                &frequency, &amplitude);
                lastAlgoTime = now;
            }

            // Send when commands change,
            // or every second as keep-alive

            if (frequency != lastFrequency ||
                amplitude != lastAmplitude ||
                now - lastSendTime >= KEEPALIVE_S)
            {
                sendCommands(frequency, amplitude);

                lastFrequency = frequency;
                lastAmplitude = amplitude;

                lastSendTime = now;
            }
        }
        else
        {
            // Suspend commands when an input is lost

            frequency = 0;
            amplitude = 0;

            lastFrequency = 0;
            lastAmplitude = 0;
        }

        // 6. Display status every second

        if (now - lastPrintTime >= 1.0)
        {
            printf("\n============================\n");

            if (heartAvailable)
                printf("Heartbeat: %d BPM\n", bpm);
            else
                printf("Heartbeat: NO DATA\n");

            if (cryAvailable)
                printf("Crying: %d%%\n", crying);
            else
                printf("Crying: NO DATA\n");

            printf("UART0 bytes: %lu\n",
                   heartReader.bytes);

            printf("UART1 bytes: %lu\n",
                   cryReader.bytes);

            printf("UART1 messages: %lu\n",
                   cryReader.messages);

            printf("UART1 errors: %lu\n",
                   cryReader.errors);

            printf("Frequency: %d\n", frequency);
            printf("Amplitude: %d\n", amplitude);

            printf("============================\n\n");

            if (ENABLE_LCD)
            {
                updateDisplay(
                    &display,
                    font,
                    bpm,
                    crying,
                    frequency,
                    amplitude,
                    heartAvailable,
                    cryAvailable
                );
            }

            lastPrintTime = now;
        }

        fflush(stdout);

        sleep_msec(TICK_MS);
    }

    // ================= CLEANUP =================

    if (ENABLE_LCD)
        display_destroy(&display);

    uart_destroy(UART0);
    uart_destroy(UART1);

    pynq_destroy();

    return 0;
}
#endif