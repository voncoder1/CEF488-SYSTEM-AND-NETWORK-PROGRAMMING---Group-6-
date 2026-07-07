#include <stdio.h>
#include "mandelbrot.h"

void compute_row(int row, unsigned char *pixels,
                 int width, int height,
                 double center_x, double center_y,
                 double zoom, int max_iter) {
    for (int col = 0; col < width; col++) {
        double x0 = center_x + (col - width/2) * zoom;
        double y0 = center_y - (row - height/2) * zoom;
        double x = 0.0, y = 0.0;
        int iter = 0;
        while (x*x + y*y <= 4.0 && iter < max_iter) {
            double xtemp = x*x - y*y + x0;
            y = 2*x*y + y0;
            x = xtemp;
            iter++;
        }
        pixels[col] = (unsigned char)(255 * iter / max_iter);
    }
}

void write_ppm(const char *filename,
               const unsigned char *pixels,
               int width, int height) {
    FILE *f = fopen(filename, "wb");
    if (!f) {
        perror("fopen");
        return;
    }
    fprintf(f, "P5\n%d %d\n255\n", width, height);
    fwrite(pixels, 1, width * height, f);
    fclose(f);
}

