#include <stdio.h>
#include <stdlib.h>
#include "mandelbrot.h"

int main(int argc, char *argv[]) {
    if (argc != 7) {
        fprintf(stderr, "Usage: %s <width> <height> <max_iter> <center_x> <center_y> <zoom>\n", argv[0]);
        return 1;
    }

    int width = atoi(argv[1]);
    int height = atoi(argv[2]);
    int max_iter = atoi(argv[3]);
    double center_x = atof(argv[4]);
    double center_y = atof(argv[5]);
    double zoom = atof(argv[6]);

    unsigned char *pixels = malloc(width * height);
    if (!pixels) {
        perror("malloc");
        return 1;
    }

    for (int row = 0; row < height; row++) {
        compute_row(row, pixels + row * width,
                    width, height, center_x, center_y,
                    zoom, max_iter);
    }

    write_ppm("mandelbrot.ppm", pixels, width, height);

    free(pixels);
    printf("Local Mandelbrot image generated: mandelbrot.ppm\n");
    return 0;
}

