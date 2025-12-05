/* Name        : vishnu prasath d
Date        : 1-12-2025
Description : Steganography project to encode secret data into BMP image and decode it back.
*/

#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"

int main(int argc, char **argv)
{
    // Check whether user selected encode or decode mode
    if (check_operation_type(argv) == e_encode)
    {
        printf("Selected encoding\n");

        EncodeInfo encInfo;

        // Validate encode arguments (source image, secret file, output image)
        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("Read and validate encode arguments is success\n");
            printf("........Started Encoding..........\n");

            // Perform encoding of secret data into source image
            if (do_encoding(&encInfo) == e_success)
            {
                printf(".....Completed Encoding.....\n");
            }
            else
            {
                printf(".....Encoding Failed.....\n");
                return -1;
            }
        }
        else
        {
            printf("Read and validate encode arguments is failure\n");
            return -1;
        }
    }
    // Check if user selected decoding operation
    else if (check_operation_type(argv) == e_decode)
    {
        printf("Selected Decoding\n");

        DecodeInfo *decInfo;

        // Validate decode arguments (stego image, output text file)
        if (read_and_validate_decode_args(argc, argv, &decInfo) == e_success)
        {
            printf("Read and validate decode arguments is success\n");
            printf("...........Started Decoding..........\n");

            // Perform decoding of hidden data from stego image
            if (do_decoding(&decInfo) == e_success)
            {
                printf(".....Completed Decoding.....\n");
            }
            else
            {
                printf(".....Decoding Failed.....\n");
                return -1;
            }
        }
        else
        {
            printf("Read and validate decode arguments is failure\n");
            return -1;
        }
    }
    else
    {
        // Print instruction for invalid option
        printf("Invalid option\nFor encoding: ./a.out -e beautiful.bmp secret.txt stego.bmp\nFor decoding: ./a.out -d stego.bmp decode.txt\n");
    }

    return 0;
}

// Identify the operation type based on command-line flag (-e for encode, -d for decode)
OperationType check_operation_type(char *argv[])
{
    if (strcmp(argv[1], "-e") == 0)
        return e_encode;
    else if (strcmp(argv[1], "-d") == 0)
        return e_decode;
    else
        return e_unsupported;
}
