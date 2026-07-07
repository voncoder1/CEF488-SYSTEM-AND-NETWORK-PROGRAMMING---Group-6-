#ifndef MANDELBROT_H
#define MANDELBROT_H

// Compute one row of the Mandelbrot set
void compute_row(int row,
                 unsigned char *pixels,
                 int width, int height,
                 double center_x, double center_y,
                 double zoom, int max_iter);

// Write the image buffer to a PPM file
void write_ppm(const char *filename,
               const unsigned char *pixels,
               int width, int height);

#endif

