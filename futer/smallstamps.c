/**
 *
 * taken from:
 *
 * https://stackoverflow.com/a/67731965/1357133
 *
 * it's part of the poster's github repo, which can be found here:
 *
 * https://github.com/ElectricRCAircraftGuy/eRCaGuy_hello_world
 *
 * original license text follows:

MIT License

Copyright (c) 2020 Gabriel Staples

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

 */

#define _POSIX_C_SOURCE 199309L

#include <time.h>
#include <stdint.h>

#include "futypes.h"

#define SEC_TO_MS(sec) ((sec) * 1000)
#define SEC_TO_US(sec) ((sec) * 1000 * 1000)
#define SEC_TO_NS(sec) ((sec) * 1000 * 1000 * 1000)

#define NS_TO_SEC(ns)  ((ns) / 1000000000)
#define NS_TO_MS(ns)   ((ns) / 1000000)
#define NS_TO_US(ns)   ((ns) / 1000)

futer_millis millis() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    futer_millis ms = SEC_TO_MS((futer_seconds) ts.tv_sec)
                      + NS_TO_MS((futer_nanos) ts.tv_nsec);
    return ms;
}

futer_micros micros() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    futer_micros us = SEC_TO_US((futer_seconds) ts.tv_sec)
                      + NS_TO_US((futer_nanos) ts.tv_nsec);
    return us;
}

futer_nanos nanos() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    futer_nanos ns =
        SEC_TO_NS((futer_seconds) ts.tv_sec) + (futer_nanos) ts.tv_nsec;
    return ns;
}
