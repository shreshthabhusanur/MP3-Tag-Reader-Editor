#include "mp3.h"

//Convert 4-byte Big Endian size from MP3 header to Little Endian int
unsigned int big_to_little_endian(unsigned char *bytes) {
    return ((unsigned int)bytes[0] << 24) |
           ((unsigned int)bytes[1] << 16) |
           ((unsigned int)bytes[2] << 8)  |
           ((unsigned int)bytes[3]);
}

//Convert Little Endian int to 4-byte Big Endian array
void little_to_big_endian(unsigned int size, unsigned char *bytes) {
    bytes[0] = (size >> 24) & 0xFF;
    bytes[1] = (size >> 16) & 0xFF;
    bytes[2] = (size >> 8)  & 0xFF;
    bytes[3] = size & 0xFF;
}

//Validate .mp3 extension
Status read_and_validate_view_args(char *argv[], TagInfo *tagInfo) {
    char *ext = strrchr(argv[2], '.');
    if (ext != NULL && strcmp(ext, ".mp3") == 0) {
        tagInfo->mp3_fname = argv[2];
        return e_success;
    }
    printf("ERROR: File must have a .mp3 extension.\n");
    return e_failure;
}

//Check ID3 signature and Version (03 00)
Status validate_mp3_header(FILE *fptr) {
    char id3[4] = {0};
    unsigned char version[2] = {0};

    rewind(fptr);
    if (fread(id3, 1, 3, fptr) != 3) return e_failure;
    if (strcmp(id3, "ID3") != 0) {
        printf("ERROR: Not a valid ID3 MP3 file.\n");
        return e_failure;
    }

    if (fread(version, 1, 2, fptr) != 2) return e_failure;
    if (version[0] != 0x03 || version[1] != 0x00) {
        printf("ERROR: Unsupported ID3 version. Expected ID3v2.3 (03 00).\n");
        return e_failure;
    }

    return e_success;
}

Status view_mp3_tags(TagInfo *tagInfo) {
    tagInfo->fptr_mp3 = fopen(tagInfo->mp3_fname, "rb");
    if (tagInfo->fptr_mp3 == NULL) {
        perror("fopen");
        return e_failure;
    }

    if (validate_mp3_header(tagInfo->fptr_mp3) == e_failure) {
        fclose(tagInfo->fptr_mp3);
        return e_failure;
    }

    //Skip 10-byte ID3 Header
    fseek(tagInfo->fptr_mp3, 10, SEEK_SET);

    char tag[5] = {0};
    unsigned char size_bytes[4];
    unsigned int size;
    char *buffer;

    //Scan frames until null padding is reached
    while (fread(tag, 1, 4, tagInfo->fptr_mp3) == 4) {
        tag[4] = '\0';

        //Stop if we hit null padding
        if (tag[0] == 0) break;

        if (fread(size_bytes, 1, 4, tagInfo->fptr_mp3) != 4) break;
        size = big_to_little_endian(size_bytes);

        if (size <= 1) {
            fseek(tagInfo->fptr_mp3, 2 + size, SEEK_CUR);
            continue;
        }

        //Skip 2 bytes of frame flags + 1 byte of text encoding
        fseek(tagInfo->fptr_mp3, 3, SEEK_CUR);

        buffer = (char *)malloc(size);
        if (buffer == NULL) {
            fclose(tagInfo->fptr_mp3);
            return e_failure;
        }

        //Read (size - 1) bytes since 1 byte was encoding
        if (fread(buffer, 1, size - 1, tagInfo->fptr_mp3) != size - 1) {
            free(buffer);
            break;
        }
        buffer[size - 1] = '\0';

        //Store into respective TagInfo variable
        if (strcmp(tag, "TIT2") == 0) {
            strncpy(tagInfo->title, buffer, sizeof(tagInfo->title) - 1);
        } else if (strcmp(tag, "TPE1") == 0) {
            strncpy(tagInfo->artist, buffer, sizeof(tagInfo->artist) - 1);
        } else if (strcmp(tag, "TALB") == 0) {
            strncpy(tagInfo->album, buffer, sizeof(tagInfo->album) - 1);
        } else if (strcmp(tag, "TYER") == 0) {
            strncpy(tagInfo->year, buffer, sizeof(tagInfo->year) - 1);
        } else if (strcmp(tag, "TCON") == 0) {
            strncpy(tagInfo->content_type, buffer, sizeof(tagInfo->content_type) - 1);
        } else if (strcmp(tag, "COMM") == 0) {
            strncpy(tagInfo->comment, buffer, sizeof(tagInfo->comment) - 1);
        }

        free(buffer);
    }

    //Display Formatted Output
    printf("------------------------------------------------------------------\n");
    printf("MP3 Tag Reader and Editor for ID3v2.3\n");
    printf("------------------------------------------------------------------\n");
    printf("Title   :   %s\n", tagInfo->title);
    printf("Artist  :   %s\n", tagInfo->artist);
    printf("Album   :   %s\n", tagInfo->album);
    printf("Year    :   %s\n", tagInfo->year);
    printf("Music   :   %s\n", tagInfo->content_type);
    printf("Comment :   %s\n", tagInfo->comment);
    printf("------------------------------------------------------------------\n");

    fclose(tagInfo->fptr_mp3);
    return e_success;
}
