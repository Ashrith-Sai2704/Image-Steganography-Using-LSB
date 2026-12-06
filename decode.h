#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include <string.h>
#include "common.h"

typedef struct DecodeInfo
{
    char stego_name[30];
    FILE *stego_img_fptr;

    char output_secret_file[30];
    FILE *output_secret_fptr;

    char secret_extn[7];
    int secret_extn_size;

    unsigned long int secret_file_size;

} DecodeInfo;


/* Function declarations */

/* Read and validate Encode args from argv */
Status validate_decode_args(char *argv[], DecodeInfo *decinfo);

/* To open image files */
Status open_img_files(DecodeInfo *decinfo);

/* to skip the BMP headre(54 bytes) */
Status skip_bmp_header(DecodeInfo *decinfo);

/* Decode 1 byte from LSB of image generated */
Status decode_1byte_from_lsb(FILE *fptr, char *data);

/* Decode 4 byte from LSB of image generated */
Status decode_4bytes_from_lsb(FILE *fptr, int *data);

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decinfo);

/* Decode secret file extension */
Status decode_secret_file_extn_size(DecodeInfo *decinfo);

/* Decode secret file extenstion */
Status decode_secret_file_extn(DecodeInfo *decinfo);

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decinfo);

/* To open output secret file */
Status open_output_secret_file(DecodeInfo *decinfo);

/* Decode secret file data*/
Status decode_secret_file_data(DecodeInfo *decinfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decinfo);

#endif
