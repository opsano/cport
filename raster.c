// rasterization functions
#include "raster.h"
#include "cimports.h"
#include "vecmath.h"
#include "model.h"

void draw_pixel_to_file(FILE* f, pixel pix){
	fputc(pix.red, f);
	fputc(pix.green, f);
	fputc(pix.blue, f);
	return;
}



