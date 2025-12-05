/* encode.c */

/*
Name        :   vishnu prasath
Date        :   12-12-2025
Description :   Implements LSB steganography encoding.
                Secret data from a text file is hidden inside a BMP image.
                Output is a new BMP image that visually looks the same but
                contains hidden data.

Input       :   Encoding:
                    ./a.out -e beautiful.bmp secret.txt stego.bmp

                Decoding:
                    ./a.out -d stego.bmp decode.txt

Output      :   - Displays step-by-step encoding or decoding process.
*/

#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* ------------------------------------------------------------------------- */
/* 
 * get_image_size_for_bmp()
 * Reads BMP header to extract width and height.
 * Image capacity = width * height * 3 bytes (24-bit RGB)
 * BMP width & height stored at offset 18.
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Seek to byte offset 18 (where width is stored)
    fseek(fptr_image, 18, SEEK_SET);

    // Read width
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read height
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return total usable bytes for data hiding
    return width * height * 3;
}

/* ------------------------------------------------------------------------- */
/*
 * open_files()
 * Opens source image, secret file, and output stego image.
 * Returns e_success on success, e_failure on any failure.
 */
Status open_files(EncodeInfo *encInfo)
{
    // Open source BMP image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    // Open secret text file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    // Open output stego BMP file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * read_and_validate_encode_args()
 * Validates command-line arguments for encoding mode.
 * Checks:
 *   - 2nd arg: .bmp file
 *   - 3rd arg: .txt file
 * Sets file names inside EncodeInfo struct.
 */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // Validate source BMP image
    if (strcmp(strstr(argv[2], "."), ".bmp") == 0)
        encInfo->src_image_fname = argv[2];
    else
        return e_failure;

    // Validate secret file (.txt)
    if (strcmp(strstr(argv[3], "."), ".txt") == 0)
        encInfo->secret_fname = argv[3];
    else
        return e_failure;

    // Optional stego output filename
    if (argv[4] != NULL)
        encInfo->stego_image_fname = argv[4];
    else
        encInfo->stego_image_fname = "stego.bmp";

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * check_capacity()
 * Ensures source image has enough capacity to store:
 *   magic string + extension size + extension + file size + data
 */
Status check_capacity(EncodeInfo *encInfo)
{
 
    // get image source image size 
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    
    // get secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // Total bits required = (headers + data) * 8
    if (encInfo->image_capacity > ( (2 + 4 + 4 + 4 + encInfo->size_secret_file) * 8 ))
        return e_success;
    else
        return e_failure;
}

/* ------------------------------------------------------------------------- */
/*
 * get_file_size()
 * Returns size of a file in bytes.
 */
uint get_file_size(FILE *fptr)
{
    // move the pointer to last the file to get size of the file
    fseek(fptr, 0, SEEK_END);
    return ftell(fptr);
}

/* ------------------------------------------------------------------------- */
/*
 * copy_bmp_header()
 * Copies first 54 bytes from source BMP to stego BMP.
 * These bytes contain file metadata (BITMAP header).
 */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    fseek(fptr_src_image, 0, SEEK_SET);
    char str[54];

    // read source file header
    fread(str, 54, 1, fptr_src_image);

    // write the destination file header
    fwrite(str, 54, 1, fptr_dest_image);

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * encode_magic_string()
 * Encodes predefined magic string into image.
 */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // encode "#*" magic string -> destination file
    encode_data_to_image(magic_string, strlen(magic_string),
                         encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
    return e_success;
}

/* ------------------------------------------------------------------------- */
// encode secrete extension e.g-->(.txt)

Status encode_secret_file_extn(char *file_extn, EncodeInfo *encInfo)
{


    encode_data_to_image(file_extn, strlen(file_extn),
                         encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
    return e_success;
}

/* ------------------------------------------------------------------------- */
// store secret file data
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // temp string for data
    char str[encInfo->size_secret_file];

    // set the pointer to starting point
    fseek(encInfo->fptr_secret, 0, SEEK_SET);

    // read the secret file data  
    fread(str, encInfo->size_secret_file, 1, encInfo->fptr_secret);

    // Encode file data into image
    encode_data_to_image(str, strlen(str),
                            encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * encode_data_to_image()
 * Encodes each byte of data into 8 bytes of image data.
 * Uses LSB replacement to store bits.
 */
Status encode_data_to_image(char *data, int size,
                            FILE *fptr_src_image, FILE *fptr_stego_image,
                            EncodeInfo *encInfo)
{
    int i;
    for (i = 0; i < size; i++)
    {
        // Read 8 bytes from image (1 byte per bit)
        fread(encInfo->image_data, 8, 1, fptr_src_image);

        // Encode one byte into 8 bytes
        encode_byte_to_lsb(data[i], encInfo->image_data);

        // Write modified bytes
        fwrite(encInfo->image_data, 8, 1, fptr_stego_image);
    }
}

/* ------------------------------------------------------------------------- */
/*
 * encode_byte_to_lsb()
 * Encodes 1 byte (8 bits) into 8 bytes of image data.
 * LSB of each image byte stores one bit of the data.
 */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int i;
    for (i = 0; i < 8; i++)
    {
        // Clear LSB, then insert bit: MSB → LSB order
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((data >> (7 - i)) & 1);
    }
}

/* ------------------------------------------------------------------------- */
/*
 * encode_extn_size()
 * Stores the length of extension string using 32 bits.
 */
Status encode_extn_size(int size, EncodeInfo *encInfo)
{
    char str[32];

    // read the source 
    fread(str, 32, 1, encInfo->fptr_src_image);

    encode_size_to_lsb(size, str);
   
    // write the file extend size
    fwrite(str, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

/* ------------------------------------------------------------------------- */
Status encode_secret_file_size(int file_size, EncodeInfo *encInfo)
{
    char str[32];

    // read 4byte from the source file
    fread(str, 32, 1, encInfo->fptr_src_image);

    
    encode_size_to_lsb(file_size, str);
    

    fwrite(str, 32, 1, encInfo->fptr_stego_image);

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * encode_size_to_lsb()
 * Stores 32-bit integer value (size) into 32 bytes of image data.
 */
Status encode_size_to_lsb(int size, char *image_buffer)
{
    int i;

    for (i = 0; i < 32; i++)
    {
        image_buffer[i] =(image_buffer[i] & 0xFE) | ((size >> (31 - i)) & 1);
    }
}

/* ------------------------------------------------------------------------- */
/*
 * copy_remaining_img_data()
 * After encoding all data, copies the rest of the image bytes unchanged.
 */
Status copy_remaining_img_data(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char ch;

    // copy until EOF ==> reached
    while (fread(&ch, 1, 1, fptr_src_image) > 0)
        fwrite(&ch, 1, 1, fptr_dest_image);

    return e_success;
}

/* ------------------------------------------------------------------------- */
/*
 * do_encoding()
 * Main encoding workflow:
 * 1. Open files
 * 2. Check capacity
 * 3. Copy BMP header
 * 4. Encode:
 *      magic string
 *      extension length
 *      extension
 *      secret file size
 *      secret data
 * 5. Copy remaining image
 */
Status do_encoding(EncodeInfo *encInfo)
{
    // if (result == e_ncode)
    if (open_files(encInfo) == e_success)
    {
        printf("Open files is a success\n");

        // check enough capacity for storing information
        if (check_capacity(encInfo) == e_success)
        {
            printf("Check capacity is a success\n");

            // copy first 54 bytes to header
            if (copy_bmp_header(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_success)
            {
                printf("Copied bmp header successfully\n");

                // encode magic_string to the after 54 bytes after header 
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    printf("Encoded magic string successfully\n");

                    // Extract extension part from file name
                    strcpy(encInfo->extn_secret_file,
                           strstr(encInfo->secret_fname, "."));

                    if (encode_extn_size(strlen(encInfo->extn_secret_file),
                                         encInfo) == e_success)
                    {
                        printf("Encoded the extn size\n");

                        if (encode_secret_file_extn(encInfo->extn_secret_file,
                                                    encInfo) == e_success)
                        {
                            printf("encoded secret file extn\n");

                            if (encode_secret_file_size(encInfo->size_secret_file,
                                                        encInfo) == e_success)
                            {
                                printf("Encoded secret file size\n");

                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    printf("Encoded secret file data\n");

                                    if (copy_remaining_img_data(
                                            encInfo->fptr_src_image,
                                            encInfo->fptr_stego_image) == e_success)
                                    {
                                        printf("copied remaining data\n");
                                    }
                                    else
                                    {
                                        printf("failed to copy remaining data\n");
                                        return e_failure;
                                    }
                                }
                                else
                                {
                                    printf("Failed to encode secret file data\n");
                                    return e_failure;
                                }
                            }
                            else
                            {
                                printf("Failed to encode secret file size\n");
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("Failed to encode secret file extn\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("Failed to encode the extn size\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("Failed to encode magic string\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Failed to copy bmp header\n");
                return e_failure;
            }
        }
        else
        {
            printf("Check capacity is a failure\n");
            return e_failure;
        }
    }
    else
    {
        printf("Open files is failure\n");
        return e_failure;
    }

    return e_success;
}
