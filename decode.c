#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"


/* Validate decode arguments */
//checking whether the input images is of BMP extension or not.
Status validate_decode_args(char *argv[], DecodeInfo *decinfo){
    if (argv[2] == NULL || strstr(argv[2], ".bmp") == NULL){
        printf("Error: Image should be in BMP format only\n");
        return failure;
    }
    // if yes,store it in structure
    strcpy(decinfo->stego_name, argv[2]);
    //checking whether se
    if (argv[3] == NULL)
    {
        strcpy(decinfo->output_secret_file, "stegano");
    }
    else
    {
        if (strchr(argv[3], '.') != NULL){
            printf("Error: Output file should not have extension\n");
            return failure;
        }
        //storing in the structure
        strcpy(decinfo->output_secret_file, argv[3]);
    }
    return success;
}

/* Open stego image */
Status open_img_files(DecodeInfo *decinfo){
    decinfo->stego_img_fptr = fopen(decinfo->stego_name, "rb");//open image in binary read mode
    if (decinfo->stego_img_fptr == NULL)//if it is numm report an error
    {
        printf("Unable to open stego image\n");
        return failure;
    }
    return success;//else return success
}

/* Skip BMP header */
//BMP image consists of 54 bytes of header which should not be modified so skipping those bytes
Status skip_bmp_header(DecodeInfo *decinfo){
    if (fseek(decinfo->stego_img_fptr, 54, SEEK_SET) != 0)
    {
        printf("Error: Unable to skip BMP header\n");
        return failure;
    }
    return success;
}

/* Decode 1 byte from LSB */
Status decode_1byte_from_lsb(FILE *fptr, char *data)
{
    unsigned char buffer[8];//temp buffer to store data
    unsigned char ch = 0;
    if (fread(buffer, 1, 8, fptr) != 8)
    {
        printf("Error: Unable to read image data\n");
        return failure;
    }
    for (int i = 0; i < 8; i++)
    {
        ch = (ch << 1) | (buffer[i] & 1);
    }
    *data = (char)ch;
    return success;
}

/* Decode 4 bytes from LSB */
Status decode_4bytes_from_lsb(FILE *fptr, int *data){
    unsigned char buffer[32];
    unsigned int value = 0;
    //reading the image data and storing in buffer.
    if (fread(buffer, 1, 32, fptr) != 32)
    {
        printf("Error: Unable to read image data\n");
        return failure;
    }
    for (int i = 31; i >=0; i--)
    {
        value = (value << 1) | (buffer[i] & 1);
    }
    *data = (int)value;
    return success;
}

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decinfo){
    char magic_string[strlen(MAGIC_STRING) + 1];
    char decoded_char;
    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        if (decode_1byte_from_lsb(decinfo->stego_img_fptr,&decoded_char) == failure)
        {
            return failure;
        }
        magic_string[i] = decoded_char;
    }
    //adding the NULL character at the end of magic string.
    magic_string[strlen(MAGIC_STRING)] = '\0';
    if (strcmp(magic_string, MAGIC_STRING) == 0){
        printf("Magic string decoded successfully\n");
        return success;
    }
    printf("Magic string does not match\n");
    return failure;
}

/* Decode extension size */
Status decode_secret_file_extn_size(DecodeInfo *decinfo){
    if (decode_4bytes_from_lsb(decinfo->stego_img_fptr,&decinfo->secret_extn_size) == failure)
    {
        return failure;
    }
    printf("Decoded extension size = %d\n",decinfo->secret_extn_size);
    if (decinfo->secret_extn_size <= 0 ||decinfo->secret_extn_size >= sizeof(decinfo->secret_extn))
    {
        printf("Error: Invalid secret file extension size\n");
        return failure;
    }
    return success;
}

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decinfo){
    char ch;
    for (int i = 0; i < decinfo->secret_extn_size; i++)
    {
        if (decode_1byte_from_lsb(decinfo->stego_img_fptr,&ch) == failure)
        {
            return failure;
        }
        decinfo->secret_extn[i] = ch;
    }
    decinfo->secret_extn[decinfo->secret_extn_size] = '\0';
    strcat(decinfo->output_secret_file, decinfo->secret_extn);
    printf("Secret file extension decoded successfully\n");
    return success;
}

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decinfo){
    int size;
    //performing decoding of 4 bytes from LSB.
    if (decode_4bytes_from_lsb(decinfo->stego_img_fptr, &size) == failure)
    {
        return failure;
    }
    if (size < 0)
    {
        printf("Error: Invalid secret file size\n");
        return failure;
    }
    decinfo->secret_file_size = (unsigned long int)size;
    printf("Secret file size decoded successfully\n");
    return success;
}

/* Open output secret file */
Status open_output_secret_file(DecodeInfo *decinfo){
    decinfo->output_secret_fptr =fopen(decinfo->output_secret_file, "wb");//opening secret file in write binary mode.
    if (decinfo->output_secret_fptr == NULL)
    {
        printf("Error: Unable to create output secret file\n");
        return failure;
    }
    return success;
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decinfo){
    unsigned char ch;
    for (unsigned long int i = 0;i < decinfo->secret_file_size; i++)
    {
        if (decode_1byte_from_lsb(decinfo->stego_img_fptr,(char *)&ch) == failure)
        {
            printf("Error: Unable to decode secret file data\n");
            return failure;
        }
        if (fwrite(&ch, 1, 1, decinfo->output_secret_fptr) != 1)
        {
            printf("Error: Unable to write secret file data\n");
            return failure;
        }
    }
    printf("Secret file data decoded successfully\n");
    return success;
}

/* Main decoding function */
//In this function we call all the functions to happen.
Status do_decoding(DecodeInfo *decinfo){
    if (open_img_files(decinfo) == failure){
        return failure;
    }
    
    if (skip_bmp_header(decinfo) == failure){
        return failure;
    }

    if (decode_magic_string(decinfo) == failure){
        return failure;
    }

    if (decode_secret_file_extn_size(decinfo) == failure){
        return failure;
    }

    if (decode_secret_file_extn(decinfo) == failure){
       return failure;
    }

    if (decode_secret_file_size(decinfo) == failure){
        return failure;
    }

    if (open_output_secret_file(decinfo) == failure){
        return failure;
    }

    if (decode_secret_file_data(decinfo) == failure){
        return failure;
    }

    fclose(decinfo->stego_img_fptr);//closing the files
    fclose(decinfo->output_secret_fptr);//closing the files

    decinfo->stego_img_fptr = NULL;
    decinfo->output_secret_fptr = NULL;
    
    printf("Decoding completed successfully!\n");
    return success;
}
