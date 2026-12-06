#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "common.h"

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
unsigned int get_image_size_for_bmp(FILE *fptr_image)
{
    unsigned int width, height;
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

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: success or failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    encInfo->src_image_fptr = fopen(encInfo->src_image_fname, "rb");//opening the image file in binary read mode.

    // is the image is NULL return error.
    if (encInfo->src_image_fptr == NULL)
    {
    	printf("Unable to open source image\n");
        return failure;
    }
    //Opening the secret file in binary read mode.
    encInfo->secret_fptr = fopen(encInfo->secret_fname, "rb");
    //if the file is empty return NULL.
    if (encInfo->secret_fptr == NULL)
    {
        printf("Unable to open secret file\n");
        fclose(encInfo->src_image_fptr);
    	return failure;
    }
    //Open the output image in write binary mode to copy the contents.
    encInfo->output_image_fptr = fopen(encInfo->output_image_fname, "wb");
    if (encInfo->output_image_fptr == NULL)
    {
    	printf("Unable to create output image\n");
        fclose(encInfo->src_image_fptr);
        fclose(encInfo->secret_fptr);
        return failure;
    }
    printf("Files opened succesfully\n");
    return success;
}
/* Checking the operation type */
Opr_type check_operation(char *option)
{
    if (strcmp(option, "-e") == 0){
        return encode;
    }
    else if (strcmp(option, "-d") == 0){
        return decode;
    }
    else{
        return unsupported;
    }
}

/* Validating the encoding arguments supplied through command line arguments */
Status validate_encode_args(char *argv[], EncodeInfo *encInfo){
    if(strstr(argv[2],".bmp")==NULL){
        printf("Error Image should be in BMP Format only\n");
        return failure;
    }
    //storing the image in structure
    encInfo->src_image_fname=argv[2];
    //checking ehrthrt the secret file is provided or not 
    if(argv[3]==NULL){
        printf("Error Secret file not provided\n");
        return failure;
    }
    //if provided store it in structure.
    encInfo->secret_fname=argv[3];
    char *ext=strrchr(argv[3],'.');
    if(ext==NULL){
        printf("Error Secret file extension not there\n");
        return failure;
    }
    strcpy(encInfo->secret_extn,ext);
    encInfo->secret_extn_size=strlen(encInfo->secret_extn);
    //checking whether the output image file name is supplied or not(optional).
    if(argv[4]==NULL){
        encInfo->output_image_fname="stegano.bmp";//if not provided assign it whith stegano.bmp as default.
    }
    else{
        //if provided checking whether it is .BMP extension or not.
        if(strstr(argv[4],".bmp")==NULL)
        {
            printf("Error Output file should be .BMP extension only\n");
            return failure;
        }
        //storing into the structure.
        encInfo->output_image_fname=argv[4];
    }
    return success;
}

/* Encoding seceret file size */
Status encode_secret_file_size(EncodeInfo *encInfo)
{
    char image_buffer32[32];//temp buffer to store data
    if (fread(image_buffer32, 1, 32,encInfo->src_image_fptr) != 32){
        return failure;
    }
    if (encode_4byte_to_lsb((int)encInfo->secret_file_size,image_buffer32) == failure){
        return failure;
    }
    if (fwrite(image_buffer32, 1, 32,encInfo->output_image_fptr) != 32){
        return failure;
    }
    printf("Secret file size encoded successfully\n");
    return success;
}

/* Do encoding */
//in this function we call all other functions.
Status do_encoding(char *argv[], EncodeInfo *encInfo){
    printf("Started encoding process\n");
    if(open_files(encInfo) == failure){
        return failure;
    }
    if(check_capacity(encInfo) == failure){
        return failure;
    }
    rewind(encInfo->src_image_fptr);
    if(copy_bmp_header(encInfo) == failure){
        return failure;
    }
    if(encode_magic_string(MAGIC_STRING,encInfo) == failure){
        return failure;
    }
    if(encode_secret_file_extn(encInfo) == failure){
        return failure;
    }
    if (encode_secret_file_size(encInfo) == failure){
        return failure;
    }
    if(encode_secret_file_data(encInfo) == failure){
        return failure;
    }
    if(copy_remaining_img_data(encInfo) == failure){
        return failure;
    }
    //closing the opened files.
    fclose(encInfo->src_image_fptr);
    fclose(encInfo->secret_fptr);
    fclose(encInfo->output_image_fptr);
    return success;
}

/* check capacity */
Status check_capacity(EncodeInfo *encInfo){
    int img_capacity;
    img_capacity=get_image_size_for_bmp(encInfo->src_image_fptr);
    encInfo->secret_file_size=get_file_size(encInfo->secret_fptr);
    int encoding_things=((strlen(MAGIC_STRING) + sizeof(int) + encInfo->secret_extn_size + sizeof(int) + encInfo->secret_file_size)*8);
    //checking the capacity whether image can store secret data or not.
    if(img_capacity >= encoding_things){
        printf("Image Capacity checeked Successfully\n");
        return success;
    }
    else{
        return failure;
    }
}

//unsigned int get_image_size_for_bmp(FILE *fptr_image);

/* Get secret file size */
unsigned int get_file_size(FILE *fptr){
    fseek(fptr,0,SEEK_END);//keeping the pointer at the end.
    unsigned int size=ftell(fptr);//ftell is used to tell the size in bytes.
    rewind(fptr);//beinging back to starting position.
    return size;
}

Status copy_bmp_header(EncodeInfo *encInfo){
    char buffer[54];//temp buffer to store data
    //copying the data from input image to buffer.
    if (fread(buffer, 1, 54, encInfo->src_image_fptr) != 54){
        printf("ERROR :  reading BMP header\n");
        return failure;
    }
    //writing the data from buffer to output image.
    if (fwrite(buffer, 1, 54, encInfo->output_image_fptr) != 54){
        printf("ERROR : writing BMP header\n");
        return failure;
    }
    // if success
    printf("BMP header copied successfully\n");
    return success;
}

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    char image_buffer[8];//temp buffer

    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        if (fread(image_buffer, 1, 8, encInfo->src_image_fptr) != 8)
        {
            printf("Error reading image data\n");
            return failure;
        }

        if (encode_1byte_to_lsb(magic_string[i], image_buffer) == failure)
        {
            return failure;
        }

        if (fwrite(image_buffer, 1, 8, encInfo->output_image_fptr) != 8)
        {
            printf("Error writing image data\n");
            return failure;
        }
    }

    printf("Magic String Encoded\n");
    return success;
}

/* Encode secret file extenstion */ 
Status encode_secret_file_extn(EncodeInfo *encInfo)
{
    char image_buffer32[32];
    char image_buffer8[8];

    /* Encode extension size */
    printf("Encoding extension size = %d\n",encInfo->secret_extn_size);
    if(fread(image_buffer32, 1, 32,encInfo->src_image_fptr) != 32){
        return failure;
    }
    if(encode_4byte_to_lsb(encInfo->secret_extn_size,image_buffer32) == failure){
        return failure;
    }
    if (fwrite(image_buffer32, 1, 32,encInfo->output_image_fptr) != 32){
        return failure;
    }

    /* Encode extension characters */
    for (int i = 0; i < encInfo->secret_extn_size; i++)
    {
        if (fread(image_buffer8,1,8,encInfo->src_image_fptr) != 8){
            return failure;
        }

        if (encode_1byte_to_lsb(encInfo->secret_extn[i],image_buffer8) == failure){
            return failure;
        }

        if (fwrite(image_buffer8,1,8,encInfo->output_image_fptr) != 8){
            return failure;
        }
    }
    printf("Secret file extension encoded\n");
    return success;
}

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char secret_ch;
    char image_buffer[8];

    //here the secret data is encoding into image using functions.
    for (int i = 0; i < encInfo->secret_file_size; i++)
    {
        //reading a character from secret file and storing in secret_ch.
        if (fread(&secret_ch, 1, 1, encInfo->secret_fptr) != 1)
        {
            printf("Error reading secret file\n");
            return failure;
        }

        // 
        if (fread(image_buffer, 1, 8, encInfo->src_image_fptr) != 8)
        {
            printf("Error reading image data\n");
            return failure;
        }

        // encoding the 1 bytes of data into LSB to store the secret data.
        if (encode_1byte_to_lsb(secret_ch, image_buffer) == failure)
        {
            return failure;
        }

        // writing from buffer to output image.
        if (fwrite(image_buffer, 1, 8, encInfo->output_image_fptr) != 8)
        {
            printf("Error writing image data\n");
            return failure;
        }
    }
    printf("Secret file data encoded successfully\n");
    return success;
}

/* Encode 1 byte into LSB of image data array */
Status encode_1byte_to_lsb(char data, char *buffer_8){
    int get_msb;
    for(int i=7;i>=0;i--){
    get_msb=((data & (1<<i))>>i);
    buffer_8[7-i]=(buffer_8[7-i] & (~1));
    buffer_8[7-i]=buffer_8[7-i] | get_msb;
    }
    return success;
}

/* Encode 4byte(int) into LSB of image data array */
Status encode_4byte_to_lsb(int data, char *buffer_32){
    int bit;
    for(int i = 31; i >= 0; i--)
    {
        bit = (data >> i) & 1;
        buffer_32[i] = (buffer_32[i] & ~1) | bit;
    }
    return success;
}

/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_img_data(EncodeInfo * encInfo){
    char ch;
    while(1){
        if(fread(&ch,1,1,encInfo->src_image_fptr)!=1){
            break;
        }
        fwrite(&ch,1,1,encInfo->output_image_fptr);
    }
    printf("Remaining data copied successfully\n");
    return success;
}


