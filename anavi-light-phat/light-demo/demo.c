/*
This version is for libgpiod version 2.0+
*/

#include <gpiod.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define CHIP_PATH "/dev/gpiochip0"

/* 200 Hz PWM */
#define PERIOD_NS 5000000L
#define PERIODS_PER_COLOR 200

#define CHANNELS 3

/* red - pin 9, green - pin 11, blue - pin 10 */
static const unsigned int pins[CHANNELS] = {9, 11, 10};

static volatile sig_atomic_t running = 1;

static void terminate(int sig)
{
  (void)sig;
  running = 0;
}

static struct gpiod_line_request *requestLines(void)
{
  struct gpiod_line_request *request = NULL;
  struct gpiod_chip *chip = gpiod_chip_open(CHIP_PATH);
  struct gpiod_line_settings *settings = gpiod_line_settings_new();
  struct gpiod_line_config *lineConfig = gpiod_line_config_new();
  struct gpiod_request_config *requestConfig = gpiod_request_config_new();

  if (chip && settings && lineConfig && requestConfig)
  {
    gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_INACTIVE);
    gpiod_request_config_set_consumer(requestConfig, "anavi-light-demo");

    if (0 == gpiod_line_config_add_line_settings(lineConfig, pins, CHANNELS,
                                                 settings))
    {
      request = gpiod_chip_request_lines(chip, requestConfig, lineConfig);
    }
  }

  if (!request)
  {
    perror("Unable to request GPIO lines");
  }

  gpiod_request_config_free(requestConfig);
  gpiod_line_config_free(lineConfig);
  gpiod_line_settings_free(settings);
  if (chip)
  {
    gpiod_chip_close(chip);
  }

  return request;
}

static void setPin(struct gpiod_line_request *request, int channel, int on)
{
  if (gpiod_line_request_set_value(request, pins[channel],
        on ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE) < 0)
  {
    perror("Unable to set GPIO line");
    running = 0;
  }
}

static void sleepUntil(const struct timespec *start, long offsetNs)
{
  struct timespec target = *start;
  target.tv_nsec += offsetNs;
  if (target.tv_nsec >= 1000000000L)
  {
    target.tv_nsec -= 1000000000L;
    target.tv_sec++;
  }
  clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &target, NULL);
}

/* Generate one PWM period. Color values are from 0 to 255. */
static void pwmPeriod(struct gpiod_line_request *request,
                      const uint8_t color[CHANNELS])
{
  int order[CHANNELS] = {0, 1, 2};
  struct timespec start;

  /* Sort the channels by the time at which they have to be turned off */
  for (int i = 1; i < CHANNELS; i++)
  {
    for (int j = i; j > 0 && color[order[j]] < color[order[j - 1]]; j--)
    {
      int tmp = order[j];
      order[j] = order[j - 1];
      order[j - 1] = tmp;
    }
  }

  clock_gettime(CLOCK_MONOTONIC, &start);

  for (int i = 0; i < CHANNELS; i++)
  {
    setPin(request, i, color[i] > 0);
  }

  for (int i = 0; i < CHANNELS; i++)
  {
    uint8_t value = color[order[i]];
    if (value > 0 && value < 255)
    {
      sleepUntil(&start, PERIOD_NS / 255 * value);
      setPin(request, order[i], 0);
    }
  }

  sleepUntil(&start, PERIOD_NS);
}

int main(void)
{
  struct gpiod_line_request *request = requestLines();
  if (!request)
  {
    return EXIT_FAILURE;
  }

  signal(SIGINT, terminate);
  signal(SIGTERM, terminate);

  printf("ANAVI Light pHAT Demo\n");
  printf("---------------------\n");
  printf("Press Ctrl+c to exit...\n");

  //Generate random colors
  srand((unsigned) time(NULL));
  while (running)
  {
    //Increase the chances of one of the colors to be brighter
    uint8_t color[CHANNELS];
    for (int i = 0; i < CHANNELS; i++)
    {
      color[i] = rand() % 20;
    }
    color[rand() % CHANNELS] = rand() % 256;

    for (int i = 0; running && i < PERIODS_PER_COLOR; i++)
    {
      pwmPeriod(request, color);
    }
  }

  printf("\nTurning off the lights...\n");
  for (int i = 0; i < CHANNELS; i++)
  {
    setPin(request, i, 0);
  }
  gpiod_line_request_release(request);

  return EXIT_SUCCESS;
}
