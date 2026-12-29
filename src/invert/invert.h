#ifndef INVERT_H
#define INVERT_H

#include <stdio.h>
#include <stdlib.h>

/*
 * Header for P2 (plain gray), P5 (raw gray) or P6 (raw RGB).
 *
 * width : Image width
 * height: Image height
 * max   : Maximum value of each sample
 */
typedef struct _pgm_head_t {
    int format;
    int width;
    int height;
    int max;
} pgm_head_t;

/*
 * Read the header, leaving fp at the first sample. Returns NULL on error.
 */
pgm_head_t *read_pgm_head(FILE *fp);

/*
 * Write the header and inverted samples, preserving the input format.
 * Return zero on success or a nonzero status on a read or write error.
 */
int pgm_img_inv(FILE *fp_in, FILE *fp_out, const pgm_head_t *img_head);

#endif

