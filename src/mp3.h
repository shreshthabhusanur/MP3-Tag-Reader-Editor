#ifndef MP3_H
#define MP3_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//Return Status
typedef enum {
    e_success,
    e_failure
} Status;

//Operation 
typedef enum {
    e_view,
    e_edit,
    e_help,
    e_unsupported
} OperationType;

//Structure to hold MP3 View/Edit Information
typedef struct {
    char *mp3_fname;
    FILE *fptr_mp3;

    //Tag Data Buffers
    char title[100];
    char artist[100];
    char album[100];
    char year[10];
    char content_type[100];
    char comment[200];

    //Edit Parameters
    char edit_tag[5];
    char *new_value;
} TagInfo;

//Main & Helper Prototypes
OperationType check_operation_type(char *argv[]);
void print_usage(void);
Status validate_mp3_header(FILE *fptr);
unsigned int big_to_little_endian(unsigned char *bytes);
void little_to_big_endian(unsigned int size, unsigned char *bytes);

//View Prototypes (mp3view.c)
Status read_and_validate_view_args(char *argv[], TagInfo *tagInfo);
Status view_mp3_tags(TagInfo *tagInfo);

//Edit Prototypes (mp3edit.c)
Status read_and_validate_edit_args(char *argv[], TagInfo *tagInfo);
Status edit_mp3_tag(TagInfo *tagInfo);

#endif
