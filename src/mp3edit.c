#include "mp3.h"

//Validate edit arguments: ./a.out -e -t "new-title" sample.mp3
Status read_and_validate_edit_args(char *argv[], TagInfo *tagInfo) {
    /* Map CLI option to ID3v2.3 Frame Tag */
    if (strcmp(argv[2], "-t") == 0) {
        strcpy(tagInfo->edit_tag, "TIT2");
    } else if (strcmp(argv[2], "-a") == 0) {
        strcpy(tagInfo->edit_tag, "TPE1");
    } else if (strcmp(argv[2], "-A") == 0) {
        strcpy(tagInfo->edit_tag, "TALB");
    } else if (strcmp(argv[2], "-y") == 0) {
        strcpy(tagInfo->edit_tag, "TYER");
    } else if (strcmp(argv[2], "-m") == 0) {
        strcpy(tagInfo->edit_tag, "TCON");
    } else if (strcmp(argv[2], "-c") == 0) {
        strcpy(tagInfo->edit_tag, "COMM");
    } else {
        printf("ERROR: Invalid edit option '%s'. Use -t/-a/-A/-y/-m/-c.\n", argv[2]);
        return e_failure;
    }

    //Take a duplicate of CLA argv[3]
    tagInfo->new_value = strdup(argv[3]);
    if (tagInfo->new_value == NULL) {
        printf("ERROR: Memory allocation failed.\n");
        return e_failure;
    }

    //Check .mp3 extension on argv[4]
    char *ext = strrchr(argv[4], '.');
    if (ext != NULL && strcmp(ext, ".mp3") == 0) {
        tagInfo->mp3_fname = argv[4];
        return e_success;
    }

    printf("ERROR: File must have a .mp3 extension.\n");
    free(tagInfo->new_value);
    return e_failure;
}

Status edit_mp3_tag(TagInfo *tagInfo) {
    tagInfo->fptr_mp3 = fopen(tagInfo->mp3_fname, "rb");
    if (tagInfo->fptr_mp3 == NULL) {
        perror("fopen");
        free(tagInfo->new_value);
        return e_failure;
    }

    if (validate_mp3_header(tagInfo->fptr_mp3) == e_failure) {
        fclose(tagInfo->fptr_mp3);
        free(tagInfo->new_value);
        return e_failure;
    }

    FILE *fptr_temp = fopen("temp.mp3", "wb");
    if (fptr_temp == NULL) {
        perror("fopen temp");
        fclose(tagInfo->fptr_mp3);
        free(tagInfo->new_value);
        return e_failure;
    }

    //Copy the 10-byte ID3 Header to temp.mp3
    unsigned char header[10];
    rewind(tagInfo->fptr_mp3);
    fread(header, 1, 10, tagInfo->fptr_mp3);
    fwrite(header, 1, 10, fptr_temp);

    char tag[5] = {0};
    unsigned char size_bytes[4];
    unsigned char flags[2];
    unsigned char encoding;
    unsigned int size;
    int found = 0;

    while (fread(tag, 1, 4, tagInfo->fptr_mp3) == 4) {
        tag[4] = '\0';

        //If we hit null padding, write the 4 bytes and copy remaining file 
        if (tag[0] == 0) {
            fwrite(tag, 1, 4, fptr_temp);
            break;
        }

        if (fread(size_bytes, 1, 4, tagInfo->fptr_mp3) != 4) break;
        size = big_to_little_endian(size_bytes);

        if (fread(flags, 1, 2, tagInfo->fptr_mp3) != 2) break;

        if (strcmp(tag, tagInfo->edit_tag) == 0) {
            found = 1;
            //Read original encoding byte
            fread(&encoding, 1, 1, tagInfo->fptr_mp3);

            //Skip old tag text in source file
            fseek(tagInfo->fptr_mp3, size - 1, SEEK_CUR);

            //Calculate new size (new string length + 1 encoding byte)
            unsigned int new_text_len = strlen(tagInfo->new_value);
            unsigned int new_frame_size = new_text_len + 1;
            unsigned char new_size_bytes[4];
            little_to_big_endian(new_frame_size, new_size_bytes);

            //Write updated frame header + encoding + new text to temp.mp3
            fwrite(tag, 1, 4, fptr_temp);
            fwrite(new_size_bytes, 1, 4, fptr_temp);
            fwrite(flags, 1, 2, fptr_temp);
            fwrite(&encoding, 1, 1, fptr_temp);
            fwrite(tagInfo->new_value, 1, new_text_len, fptr_temp);
            break;
        } else {
            //Copy existing frame unchanged
            fwrite(tag, 1, 4, fptr_temp);
            fwrite(size_bytes, 1, 4, fptr_temp);
            fwrite(flags, 1, 2, fptr_temp);

            char *frame_data = (char *)malloc(size);
            if (frame_data == NULL) {
                fclose(tagInfo->fptr_mp3);
                fclose(fptr_temp);
                free(tagInfo->new_value);
                return e_failure;
            }
            fread(frame_data, 1, size, tagInfo->fptr_mp3);
            fwrite(frame_data, 1, size, fptr_temp);
            free(frame_data);
        }
    }

    //Copy all remaining bytes (remaining frames + audio data) to temp.mp3
    char copy_buf[4096];
    size_t bytes_read;
    while ((bytes_read = fread(copy_buf, 1, sizeof(copy_buf), tagInfo->fptr_mp3)) > 0) {
        fwrite(copy_buf, 1, bytes_read, fptr_temp);
    }

    fclose(tagInfo->fptr_mp3);
    fclose(fptr_temp);
    free(tagInfo->new_value);

    if (!found) {
        remove("temp.mp3");
        printf("ERROR: Tag %s not found in the MP3 file.\n", tagInfo->edit_tag);
        return e_failure;
    }

    //Replace original file with updated temp.mp3
    remove(tagInfo->mp3_fname);
    rename("temp.mp3", tagInfo->mp3_fname);

    return e_success;
}
