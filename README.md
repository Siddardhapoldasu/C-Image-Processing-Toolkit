# C Image Processing Toolkit

A menu-driven image processing application written in C that performs pixel-level operations on BMP images without external image-processing libraries.

## Features

- Grayscale conversion
- Brightness adjustment (-255 to 255)
- Binary thresholding (0 to 255)
- Negative image transformation
- Sobel edge detection using 3 × 3 convolution kernels

## Concepts Used

- Structures and pointers
- Dynamic memory allocation (malloc, calloc, free)
- Binary file handling
- RGB/BGR pixel manipulation
- BMP header parsing and row padding
- Sobel gradient magnitude calculation

## Requirements

- GCC compiler
- 24-bit uncompressed BMP input image with positive height
- Standard C library and math library

## Build and Run

```bash
gcc -std=c11 -Wall -Wextra main.c -o image_processor -lm
./image_processor
```

On Windows with MinGW:

```powershell
gcc -std=c11 -Wall -Wextra main.c -o image_processor.exe -lm
.\image_processor.exe
```

Place an image named `input.bmp` in the same directory before running. Select an operation from the menu. The processed image is saved as `output.bmp`. Each run reads the original input and overwrites the previous output.

## Project Structure

```text
C-Image-Processing-Toolkit/
├── main.c
├── input.bmp
├── README.md
└── output.bmp (generated when run)
```

## How It Works

The program reads the BMP header and pixel data into a dynamically allocated array of BGR pixels. It applies the selected operation and writes the result back in BMP format, preserving row padding.

Grayscale uses the weighted formula:

```text
Gray = 0.299 × Red + 0.587 × Green + 0.114 × Blue
```

Sobel edge detection computes horizontal and vertical gradients and combines them using the gradient magnitude. Border pixels are set to black.

## Limitations

- Supports standard uncompressed 24-bit BMP images with positive height only.
- Processes one operation per run.
- Does not provide a graphical interface or live camera processing.
