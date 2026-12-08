#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
int main(int argc, char *argv[]){
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    OperationType ret;
    /* Check minimum arguments */
    if (argc < 3){
        printf("Insufficient arguments\n");
        return e_failure;
    }

    /* Check operation type */
    ret = check_operation_type(argv);

    /* Encoding */
    if (ret == e_encode){
        if (argc < 4){
            printf("Insufficient arguments for encoding\n");
            return e_failure;
        }

        if (read_and_validate_encode_args(argv, &encInfo) == e_success){
            if (do_encoding(&encInfo) == e_success){
                printf("Encoding successful\n");
            }
            else{
                printf("Encoding failed\n");
                return e_failure;
            }
        }
        else{
            printf("Invalid encoding arguments\n");
            return e_failure;
        }
    }

    /* Decoding */
    else if (ret == e_decode){
        if (read_and_validate_decode_args(argv, &decInfo) == e_success){
            if (do_decoding(&decInfo) == e_success){
                printf("Decoding successful\n");
            }
            else{
                printf("Decoding failed\n");
                return e_failure;
            }
        }
        else{
            printf("Invalid decoding arguments\n");
            return e_failure;
        }
    }

    /* Invalid operation */
    else{
        printf("Invalid operation\n");
        return e_failure;
    }
    return e_success;
}