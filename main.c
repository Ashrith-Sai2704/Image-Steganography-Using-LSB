#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "common.h"

int main(int argc, char *argv[])
{
    EncodeInfo encodeInfo;
    DecodeInfo decodeInfo;

    if( argc == 1 )
    {
	// print -> Error + usage msg
    printf("No arguments passed\n");
    printf("Usage : Encoding -./a.out -e beautiful.bmp secret.txt stegano.bmp");
    printf("Usage : Decoding - ./a.out -d stegano.bmp");
	return 0;
    }

    int opr = check_operation(argv[1]);

    if( opr == encode )
    {
	if( argc < 4 || argc > 5 )
	{
	    // print -> Error + usage msg
        printf("ERROR : Invalid encoding arguments\n");
	    return 0;
	}
    if (validate_encode_args(argv, &encodeInfo) == failure)
        {
            printf("Encoding argument validation failed\n");
            return 1;
        }

        /* Start encoding */
        if (do_encoding(argv, &encodeInfo) == success)
        {
            printf("Encoding completed successfully\n");
        }
        else
        {
            printf("Encoding failed\n");
            return 0;
        }
    }
    else if( opr == decode )
    {
	if( argc < 3 || argc > 4 )	
	{
	    // print -> Error + usage msg
        printf("ERROR : Invalid decoding arguments\n");
	    return 0;
	}
    if (validate_decode_args(argv, &decodeInfo) == failure)
        {
            printf("Decoding argument validation failed\n");
            return 1;
        }
        if (do_decoding(&decodeInfo) == success)
        {
        printf("Decoding completed successfully\n");
        }
    }
    else
    {
	// Print -> Error + usage msg
    printf("ERROR : Unsupported operation type\n");
    }
    return 0;
}
