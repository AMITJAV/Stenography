#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    //Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    //Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    //Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
    	return e_failure;
    }
    // No failure return e_success
    return e_success;
}

/* Check operation type */
OperationType check_operation_type(char *argv[]){
    if ((strcmp(argv[1], "-e") == 0) || (strcmp(argv[1], "-E") == 0)){
        return e_encode;
    }
    else if ((strcmp(argv[1], "-d") == 0) || (strcmp(argv[1], "-D") == 0)){
        return e_decode;
    }
    return e_unsupported;
}

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *extension;

    if (strstr(argv[2], ".bmp") == NULL)
    {
        return e_failure;
    }
    else
    {
        encInfo->src_image_fname = argv[2];
    }

    if (strstr(argv[3], ".txt") == NULL)
    {
        return e_failure;
    }
    else
    {
        encInfo->secret_fname = argv[3];

        extension = strrchr(argv[3], '.');

        if (extension == NULL)
        {
            return e_failure;
        }

        strcpy(encInfo->extn_secret_file, extension);
    }

    if (argv[4] != NULL)
    {
        if (strstr(argv[4], ".bmp") == NULL)
        {
            return e_failure;
        }
        else
        {
            encInfo->stego_image_fname = argv[4];
        }
    }
    else
    {
        encInfo->stego_image_fname = "encoded.bmp";
    }

    return e_success;
}
/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    if (open_files(encInfo) == e_failure)
    {
        printf("open_files failed\n");
        return e_failure;
    }

    printf("open_files successful\n");


    if (check_capacity(encInfo) == e_failure)
    {
        printf("check_capacity failed\n");
        return e_failure;
    }

    printf("check_capacity successful\n");


    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        printf("copy_bmp_header failed\n");
        return e_failure;
    }

    printf("copy_bmp_header successful\n");


    if (encode_magic_string(MAGIC_STRING,
                             encInfo) == e_failure)
    {
        printf("encode_magic_string failed\n");
        return e_failure;
    }

    printf("encode_magic_string successful\n");


    if (encode_secret_file_extn(encInfo->extn_secret_file,
                                encInfo) == e_failure)
    {
        printf("encode_secret_file_extn failed\n");
        return e_failure;
    }

    printf("encode_secret_file_extn successful\n");


    if (encode_secret_file_size(encInfo->size_secret_file,
                                encInfo) == e_failure)
    {
        printf("encode_secret_file_size failed\n");
        return e_failure;
    }

    printf("encode_secret_file_size successful\n");


    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("encode_secret_file_data failed\n");
        return e_failure;
    }

    printf("encode_secret_file_data successful\n");


    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
    {
        printf("copy_remaining_img_data failed\n");
        return e_failure;
    }

    printf("copy_remaining_img_data successful\n");


    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    uint image_capacity;
    uint secret_file_size;
    uint required_size;

    image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    secret_file_size = get_file_size(encInfo->fptr_secret);

    encInfo->size_secret_file = secret_file_size;

    printf("Image capacity = %u\n", image_capacity);
    printf("Secret file size = %u\n", secret_file_size);
    printf("Extension = %s\n", encInfo->extn_secret_file);

    required_size =
        (strlen(MAGIC_STRING)
        + strlen(encInfo->extn_secret_file)
        + sizeof(long)
        + secret_file_size) * 8;

    printf("Required size = %u\n", required_size);

    if (required_size <= image_capacity)
    {
        return e_success;
    }

    return e_failure;
}

/* Get file size */
uint get_file_size(FILE *fptr){
    fseek(fptr,0,SEEK_END);
    uint size = ftell(fptr);
    fseek(fptr,0,SEEK_SET);
    return size;
}

/* Copy bmp image header */
Status copy_bmp_header(FILE * fptr_src_image, FILE *fptr_dest_image){
    char header[54];
    fseek(fptr_src_image,0,SEEK_SET);
    if (fread(header, 1, 54, fptr_src_image) != 54) 
        return e_failure;
    if (fwrite(header, 1, 54, fptr_dest_image) != 54) 
        return e_failure;
    return e_success;
}

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo){
   if(encode_data_to_image((char*)magic_string,strlen(magic_string),
                        encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure){
                            return e_failure;
                        }
    return e_success;
}

/* Encode secret file extenstion */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo){
    if(encode_data_to_image((char*)file_extn,strlen(file_extn),
                        encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure){
                            return e_failure;
                        }
    return e_success;
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo){
    char *ptr;
    int i;
    ptr = (char *)&file_size;
    for(i=0;i<sizeof(long);i++){
        if(encode_data_to_image(&ptr[i],1,encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure){
            return e_failure;
        }
    }
    return e_success;
}

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo){
    char ch;
    while (fread(&ch,1,1,encInfo->fptr_secret) == 1){ 
         if(encode_data_to_image(&ch,1,encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure){
            return e_failure;
        }
    }
    return e_success;
}

/* Encode function, which does the real encoding */
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image,FILE *fptr_stego_image){
    int i;
    char image_buffer[8];
    for (i = 0; i < size; i++){
        if (fread(image_buffer, 1, 8, fptr_src_image) != 8){
            return e_failure;
        }
        encode_byte_tolsb(data[i], image_buffer);
        if (fwrite(image_buffer, 1, 8, fptr_stego_image) != 8){
            return e_failure;
        }
    }
    return e_success;
}

/* Encode a byte into LSB of image data array */
Status encode_byte_tolsb(char data, char *image_buffer){
    int i;
    for(i=0;i<8;i++){
        image_buffer[i] = image_buffer[i] & 0xFE | ((data >> (7 - i)) & 1);
    }
    return e_success;
}

/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest){
    char ch;
    while(fread(&ch,1,1,fptr_src) == 1){
        fwrite(&ch,1,1,fptr_dest);
    }
    return e_success;
}