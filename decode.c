#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"

/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo){
    if (strstr(argv[2], ".bmp") == NULL){
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];
    if (argv[3] != NULL){
        strcpy(decInfo->secret_fname, argv[3]);
    }
    else{
        strcpy(decInfo->secret_fname, "decoded.txt");
    }
    return e_success;
}

/* Open files */
Status open_decode_files(DecodeInfo *decInfo){
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL){
        printf("Unable to open stego image\n");
        return e_failure;
    }
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
    if (decInfo->fptr_secret == NULL){
        printf("Unable to create secret file\n");
        return e_failure;
    }
    return e_success;
}

/* Decode one byte from 8 image bytes */
char decode_byte_from_lsb(char *image_buffer){
    char data = 0;
    int i;
    for (i=0;i<8;i++){
        data = data << 1;
        data = data | (image_buffer[i] & 1);
    }
    return data;
}

/* Decode magic string */
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo){
    char image_buffer[8];
    char decoded_char;
    int i;
    for (i=0;i<strlen(magic_string);i++){
        if (fread(image_buffer, 1, 8,decInfo->fptr_stego_image) != 8){
            return e_failure;
        }
        decoded_char = decode_byte_from_lsb(image_buffer);
        if (decoded_char != magic_string[i]){
            return e_failure;
        }
    }
    return e_success;
}

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char image_buffer[8];
    int i;

    for (i = 0; i < MAX_FILE_SUFFIX; i++)
    {
        if (fread(image_buffer, 1, 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        decInfo->extn_secret_file[i] =
            decode_byte_from_lsb(image_buffer);
    }

    return e_success;
}


/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo){
    char image_buffer[8];
    char *ptr;
    int i;
    ptr = (char *)&decInfo->size_secret_file;
    for (i=0;i<sizeof(long);i++){
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8){
            return e_failure;
        }
        ptr[i] = decode_byte_from_lsb(image_buffer);
    }
    return e_success;
}


/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo){
    char image_buffer[8];
    char decoded_char;
    long i;
    for (i=0;i<decInfo->size_secret_file;i++){
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8){
            return e_failure;
        }
        decoded_char = decode_byte_from_lsb(image_buffer);
        fwrite(&decoded_char, 1, 1,decInfo->fptr_secret);
    }
    return e_success;
}

/* Perform decoding */
Status do_decoding(DecodeInfo *decInfo){
    char header[54];
    if (open_decode_files(decInfo) == e_failure){
        return e_failure;
    }
    /* Skip BMP header */
    if (fread(header, 1, 54,decInfo->fptr_stego_image) != 54){
        return e_failure;
    }

    /* Decode magic string */
    if (decode_magic_string(MAGIC_STRING,decInfo) == e_failure){
        return e_failure;
    }

    /* Decode extension */
    if (decode_secret_file_extn(decInfo) == e_failure){
        return e_failure;
    }

    /* Decode secret file size */
    if (decode_secret_file_size(decInfo) == e_failure){
        return e_failure;
    }

    /* Decode secret file data */
    if (decode_secret_file_data(decInfo) == e_failure){
        return e_failure;
    }

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_secret);
    return e_success;
}