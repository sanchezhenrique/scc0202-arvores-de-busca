#ifndef TEMPO_H
#define TEMPO_H

#include <time.h>
#include <stdlib.h>
#include <stdio.h>

static inline double tempo_ms(void) {
  struct timespec instante;
  if (clock_gettime(CLOCK_MONOTONIC, &instante) != 0) {
    perror("clock_gettime");
    exit(EXIT_FAILURE);
  }
  return instante.tv_sec * 1000.0 + instante.tv_nsec / 1000000.0;
}

#endif
