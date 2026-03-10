#ifndef JOKELAOS_KERNEL_LOADER_H
#define JOKELAOS_KERNEL_LOADER_H

#include <stdint.h>

/*
 * Load a flat binary program into a new user process.
 *   bin  — pointer to raw executable bytes
 *   size — length in bytes
 * Returns PID on success, -1 on failure.
 */
int prog_load(const uint8_t *bin, uint32_t size);

#endif
