# rtos/ - intentionally empty
No RTOS here. The ATtiny85 has 8 KB flash and 512 B RAM; FreeRTOS would use most of the RAM for
stacks alone. The clock has one job loop and two timers, so a plain superloop is simpler:
Timer0 COMPA ISR = 1 ms timebase, Timer1 = tone PWM in hardware, everything else in `app/main.c`'s loop.
Kept as a folder so the layout matches bpeos-synth and BCI.
