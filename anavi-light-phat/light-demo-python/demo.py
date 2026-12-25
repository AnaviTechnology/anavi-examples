#!/usr/bin/env python3

from random import randrange
from signal import SIGINT, SIGTERM, signal
from time import sleep

from gpiozero import InputDevice, RGBLED

# red, green, blue
PINS = (9, 11, 10)


def terminate(signum, frame):
    raise SystemExit


def random_color():
    # Increase the chances of one of the colors to be brighter
    color = [randrange(20) for _ in range(3)]
    color[randrange(3)] = randrange(256)
    # gpiozero expects values from 0 to 1
    return tuple(value / 255 for value in color)


def main():
    signal(SIGINT, terminate)
    signal(SIGTERM, terminate)

    try:
        # Closing the LED on exit turns off the lights
        with RGBLED(*PINS) as led:
            print("ANAVI Light pHAT Demo")
            print("---------------------")
            print("Press Ctrl+c to exit...")

            while True:
                led.color = random_color()
                sleep(1)
    finally:
        print("\nTurning off the lights...")
        # gpiozero leaves the pins floating, so pull them down to keep
        # the lights off after the program exits
        for pin in PINS:
            InputDevice(pin, pull_up=False)


if __name__ == "__main__":
    main()
