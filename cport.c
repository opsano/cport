#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "vecmath.h"
#include "model.h"
#include "raster.h"

int main(void){
	char *path = "out.ppm";
	FILE *f = fopen(path, "wb");
	uint16_t factor = 60;
	uint32_t width = 16*factor;
	uint32_t height = 9*factor;
	fprintf(f,"P6\n");
	fprintf(f,"%d %d\n",width, height);
	fprintf(f,"255\n");
	pixel pix;
		for(uint32_t i = 0; i < height; ++i){
		uint32_t progress = (float)(i)/height * 255;
		for(uint32_t j = 0; j < width; ++j){
			pix.red   = 0xff - progress;
			pix.green = 0x00;
			pix.blue  = 0x00 + progress;	
			draw_pixel_to_file(f, pix);	
		}
	}
	fclose(f);
	printf("Generated %s\n", path);
	return 0;
}
