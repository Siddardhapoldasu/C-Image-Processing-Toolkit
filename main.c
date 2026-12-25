#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdint.h>
#include <limits.h>

#define HEADER_SIZE 54

// Pixel structure
typedef struct {
    unsigned char blue;
    unsigned char green;
    unsigned char red;
} Pixel;

// Image structure
typedef struct {
    int width;
    int height;
    Pixel *data;
} Image;

// Read BMP image
Image *readBMP(const char *filename,
               unsigned char header[]) {

    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        printf("Error: Cannot open input image\n");
        return NULL;
    }

    if (fread(header, 1, HEADER_SIZE, file)
        != HEADER_SIZE) {
        fclose(file);
        return NULL;
    }

    if (header[0] != 'B' || header[1] != 'M') { fclose(file); return NULL; }
    uint32_t w = (uint32_t)header[18] | (uint32_t)header[19]<<8 | (uint32_t)header[20]<<16 | (uint32_t)header[21]<<24;
    uint32_t h = (uint32_t)header[22] | (uint32_t)header[23]<<8 | (uint32_t)header[24]<<16 | (uint32_t)header[25]<<24;
    uint32_t offset = (uint32_t)header[10] | (uint32_t)header[11]<<8 | (uint32_t)header[12]<<16 | (uint32_t)header[13]<<24;
    if (!w || !h || w > INT_MAX || h > INT_MAX || offset < HEADER_SIZE || (size_t)w > (size_t)INT_MAX / h || (size_t)w*h > SIZE_MAX / sizeof(Pixel)) { fclose(file); return NULL; }
    int width = (int)w, height = (int)h;
    if (header[0] != 'B' || header[1] != 'M' ||
        header[28] != 24 || header[29] != 0 ||
        header[30] != 0 || header[31] != 0 ||
        header[32] != 0 || header[33] != 0 ||
        width <= 0 || height <= 0) {

        printf("Use an uncompressed 24-bit BMP image\n");
        fclose(file);
        return NULL;
    }

    Image *img = malloc(sizeof(Image));

    if (img == NULL) {
        fclose(file);
        return NULL;
    }

    img->width = width;
    img->height = height;

    img->data = malloc(
        width * height * sizeof(Pixel)
    );

    if (img->data == NULL) {
        free(img);
        fclose(file);
        return NULL;
    }

    if (offset > LONG_MAX || fseek(file, (long)offset, SEEK_SET) != 0) { free(img->data); free(img); fclose(file); return NULL; }

    int padding = (4 - (width % 4) * 3 % 4) % 4;

    for (int y = 0; y < height; y++) {

        for (int x = 0; x < width; x++) {

            Pixel *p = &img->data[y * width + x];

            if (fread(p, 3, 1, file) != 1) {
                free(img->data);
                free(img);
                fclose(file);
                return NULL;
            }
        }

        fseek(file, padding, SEEK_CUR);
    }

    fclose(file);

    return img;
}

// Save BMP image
void saveBMP(const char *filename,
             Image *img,
             unsigned char header[]) {

    FILE *file = fopen(filename, "wb");

    if (file == NULL) {
        printf("Error saving image\n");
        return;
    }

    if (fwrite(header, 1, HEADER_SIZE, file) != HEADER_SIZE) { fclose(file); return; }

    uint32_t offset = (uint32_t)header[10] | (uint32_t)header[11]<<8 | (uint32_t)header[12]<<16 | (uint32_t)header[13]<<24;
    for (uint32_t i = HEADER_SIZE; i < offset; i++)
        fputc(0, file);

    int padding = (4 - (img->width % 4) * 3 % 4) % 4;

    for (int y = 0; y < img->height; y++) {

        for (int x = 0; x < img->width; x++) {

            Pixel p = img->data[y * img->width + x];

            if (fwrite(&p, 3, 1, file) != 1) { fclose(file); return; }
        }

        for (int i = 0; i < padding; i++)
            fputc(0, file);
    }

    int write_error = ferror(file);
    if (fclose(file) != 0 || write_error) return;

    printf("Image saved as %s\n", filename);
}

// Grayscale conversion
void grayscale(Image *img) {

    int size = img->width * img->height;

    for (int i = 0; i < size; i++) {

        Pixel *p = &img->data[i];

        unsigned char gray =
            0.299 * p->red +
            0.587 * p->green +
            0.114 * p->blue;

        p->red = gray;
        p->green = gray;
        p->blue = gray;
    }

    printf("Grayscale conversion completed\n");
}

// Limit pixel values
int clamp(int value) {

    if (value > 255)
        return 255;

    if (value < 0)
        return 0;

    return value;
}

// Brightness adjustment
void brightness(Image *img, int value) {

    int size = img->width * img->height;

    for (int i = 0; i < size; i++) {

        Pixel *p = &img->data[i];

        p->red = clamp(p->red + value);
        p->green = clamp(p->green + value);
        p->blue = clamp(p->blue + value);
    }

    printf("Brightness adjustment completed\n");
}

// Black and white threshold
void threshold(Image *img, int limit) {

    grayscale(img);

    int size = img->width * img->height;

    for (int i = 0; i < size; i++) {

        Pixel *p = &img->data[i];

        int value = p->red >= limit ? 255 : 0;

        p->red = value;
        p->green = value;
        p->blue = value;
    }

    printf("Thresholding completed\n");
}

// Negative image
void negative(Image *img) {

    int size = img->width * img->height;

    for (int i = 0; i < size; i++) {

        Pixel *p = &img->data[i];

        p->red = 255 - p->red;
        p->green = 255 - p->green;
        p->blue = 255 - p->blue;
    }

    printf("Negative image completed\n");
}

// Sobel edge detection
void sobel(Image *img) {

    grayscale(img);

    int width = img->width;
    int height = img->height;

    int gx[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };

    int gy[3][3] = {
        {-1, -2, -1},
        { 0,  0,  0},
        { 1,  2,  1}
    };

    Pixel *result = calloc(
        width * height,
        sizeof(Pixel)
    );

    if (result == NULL)
        return;

    for (int y = 1; y < height - 1; y++) {

        for (int x = 1; x < width - 1; x++) {

            int sumX = 0;
            int sumY = 0;

            for (int j = -1; j <= 1; j++) {

                for (int i = -1; i <= 1; i++) {

                    int value = img->data[
                        (y + j) * width + (x + i)
                    ].red;

                    sumX += value * gx[j + 1][i + 1];
                    sumY += value * gy[j + 1][i + 1];
                }
            }

            int edge = clamp(
                (int)sqrt(sumX * sumX + sumY * sumY)
            );

            int index = y * width + x;

            result[index].red = edge;
            result[index].green = edge;
            result[index].blue = edge;
        }
    }

    free(img->data);

    img->data = result;

    printf("Edge detection completed\n");
}

// Main function
int main(void) {

    unsigned char header[HEADER_SIZE];

    Image *img = readBMP("input.bmp", header);

    if (img == NULL)
        return 1;

    int choice;
    int value;

    printf("\n===== IMAGE PROCESSING TOOLKIT =====\n");
    printf("1. Grayscale\n");
    printf("2. Brightness adjustment\n");
    printf("3. Thresholding\n");
    printf("4. Negative image\n");
    printf("5. Sobel edge detection\n");
    printf("Enter your choice: ");

    if (scanf("%d", &choice) != 1) {
        free(img->data);
        free(img);
        return 1;
    }

    switch (choice) {

        case 1:
            grayscale(img);
            break;

        case 2:
            printf("Enter brightness (-255 to 255): ");
            if (scanf("%d", &value) != 1 ||
                value < -255 || value > 255) {
                free(img->data);
                free(img);
                return 1;
            }
            brightness(img, value);
            break;

        case 3:
            printf("Enter threshold (0 to 255): ");
            if (scanf("%d", &value) != 1 ||
                value < 0 || value > 255) {
                free(img->data);
                free(img);
                return 1;
            }
            threshold(img, value);
            break;

        case 4:
            negative(img);
            break;

        case 5:
            sobel(img);
            break;

        default:
            printf("Invalid choice\n");
            free(img->data);
            free(img);
            return 1;
    }

    saveBMP("output.bmp", img, header);

    free(img->data);
    free(img);

    return 0;
}