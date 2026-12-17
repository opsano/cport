#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#include "vecmath.h"
#include "model.h"

int main(void){
	char *path = "out.ppm";
	FILE *f = fopen(path, "wb");
	uint16_t factor = 60;
	uint32_t width = 16*factor;
	uint32_t height = 9*factor;
	fprintf(f,"P6\n");
	fprintf(f,"%d %d\n",width, height);
	fprintf(f,"255\n");
	for(uint32_t i = 0; i < height; ++i){
		for(uint32_t j = 0; j < width; ++j){
			if((i/factor + j/factor)%2){
			fputc(0xff, f);
			fputc(0x00, f);
			fputc(0x00, f);
			}
			else{
			fputc(0x00, f);
			fputc(0x00, f);
			fputc(0x00, f);

			}
		}
	}
	fclose(f);
	printf("Generated %s\n", path);
	return 0;
}
