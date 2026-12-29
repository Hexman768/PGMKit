#include "invert.h"

#include <ctype.h>
#include <limits.h>

/* Skip comments in the header and plain raster, never in binary samples. */
static int next_char(FILE *fp) {
    int c = fgetc(fp);
    if (c == '#') {
        do {
            c = fgetc(fp);
        } while (c != '\n' && c != '\r' && c != EOF);
    }
    return c;
}

static int read_number(FILE *fp) {
    int c;
    do {
        c = next_char(fp);
    } while (isspace(c));
    if (!isdigit(c))
        return -1;

    int value = 0;
    do {
        int digit = c - '0';
        if (value > (INT_MAX - digit) / 10)
            return -1;
        value = value * 10 + digit;
        c = next_char(fp);
    } while (isdigit(c));

    /* Consume just one separator after maxval: the first byte may be whitespace. */
    return isspace(c) || c == EOF ? value : -1;
}

pgm_head_t *read_pgm_head(FILE *fp) {
    if (fgetc(fp) != 'P')
        return NULL;
    int format = fgetc(fp);
    if ((format != '2' && format != '5' && format != '6') || !isspace(next_char(fp)))
        return NULL;

    int width = read_number(fp);
    int height = read_number(fp);
    int max = read_number(fp);
    if (width < 1 || height < 1 || max < 1 || max > 65535)
        return NULL;

    pgm_head_t *head = malloc(sizeof(*head));
    if (head)
        *head = (pgm_head_t){format - '0', width, height, max};
    return head;
}

static int read_sample(FILE *fp, const pgm_head_t *head) {
    if (head->format == 2)
        return read_number(fp);

    int first = fgetc(fp);
    if (first == EOF || head->max < 256)
        return first;

    /* Two-byte Netpbm samples are stored most significant byte first. */
    int second = fgetc(fp);
    return second == EOF ? EOF : (first << 8) | second;
}

int pgm_img_inv(FILE *fp_in, FILE *fp_out, const pgm_head_t *head) {
    int channels = head->format == 6 ? 3 : 1;
    if (fprintf(fp_out, "P%d\n%d %d\n%d\n", head->format, head->width,
                head->height, head->max) < 0)
        return 1;

    for (int y = 0; y < head->height; y++) {
        for (int x = 0; x < head->width; x++) {
            for (int channel = 0; channel < channels; channel++) {
                int sample = read_sample(fp_in, head);
                if (sample < 0 || sample > head->max)
                    return 1;
                int inverted = head->max - sample;
                if (head->format == 2) {
                    int line_end = x == head->width - 1 || (x + 1) % 10 == 0;
                    if (fprintf(fp_out, "%d%c", inverted, line_end ? '\n' : ' ') < 0)
                        return 1;
                } else {
                    if (head->max >= 256 && fputc(inverted >> 8, fp_out) == EOF)
                        return 1;
                    if (fputc(inverted & 255, fp_out) == EOF)
                        return 1;
                }
            }
        }
    }
    return ferror(fp_in) || ferror(fp_out);
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input file path> <output file path>\n", argv[0]);
        return 1;
    }

    FILE *fp_in = fopen(argv[1], "rb");
    if (!fp_in) {
        perror(argv[1]);
        return 2;
    }

    pgm_head_t *head = read_pgm_head(fp_in);
    if (!head) {
        fprintf(stderr, "Expected a valid P2, P5 or P6 header\n");
        fclose(fp_in);
        return 3;
    }

    FILE *fp_out = fopen(argv[2], "wb");
    if (!fp_out) {
        perror(argv[2]);
        fclose(fp_in);
        free(head);
        return 2;
    }

    int failed = pgm_img_inv(fp_in, fp_out, head);
    fclose(fp_in);
    free(head);
    if (fclose(fp_out) == EOF || failed) {
        fprintf(stderr, "Failed to read or write image samples\n");
        return 4;
    }
    return 0;
}
