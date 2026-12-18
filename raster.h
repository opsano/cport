// header for raster.c
#ifndef RASTER_H
#define RASTER_H

#include <stdint.h>
#include <stdio.h>
typedef struct pixel{
	uint8_t red;
	uint8_t green;
	uint8_t blue;
	// maybe position as well
}pixel;

void draw_pixel_to_file(FILE*, pixel);

#endif

