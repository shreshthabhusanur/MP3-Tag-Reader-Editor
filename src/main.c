#include "mp3.h"

//The MP3 Tag Reader & Editor is a command-line C utility that extracts and modifies 
//embedded ID3 metadata (such as title, artist, album, and year) within MP3 audio files.
//Built using binary file I/O, pointers, and byte-level data manipulation,
//it safely updates tag frames without corrupting the underlying audio data.

//Instructions for compiling MP3 project 

// gcc main.c mp3view.c mp3edit.c

// ./a.out --help
// ./a.out -v sample.mp3
// ./a.out -e -t "My New Title" sample.mp3
// ./a.out -v sample.mp3

// To change title
// ./a.out -e -t "New Song Title" sample.mp3

// To change artist
// ./a.out -e -a "New Artist Name" sample.mp3

// To edit album
// ./a.out -e -A "New Album Name" sample.mp3

// To change year
// ./a.out -e -y "2027" sample.mp3

// To change genre
// ./a.out -e -m "Classical" sample.mp3

// To change comment 
// ./a.out -e -c "Edited successfully" sample.mp3

// To verify change
// ./a.out -v sample.mp3


int main(int argc, char *argv[]) {
    TagInfo tagInfo;
    memset(&tagInfo, 0, sizeof(TagInfo));

    //Check for minimum Command Line Arguments
    if (argc < 2) {
        printf("ERROR: ./a.out : INVALID ARGUMENTS\n");
        print_usage();
        return e_failure;
    }

    OperationType op = check_operation_type(argv);

    if (op == e_help) {
        print_usage();
        return e_success;
    } 
    else if (op == e_view) {
        //Expected: ./a.out -v sample.mp3
        if (argc != 3) {
            printf("ERROR: ./a.out : INVALID ARGUMENTS\n");
            print_usage();
            return e_failure;
        }
        if (read_and_validate_view_args(argv, &tagInfo) == e_success) {
            if (view_mp3_tags(&tagInfo) == e_failure) {
                printf("ERROR: Failed to view MP3 tags.\n");
                return e_failure;
            }
        } else {
            return e_failure;
        }
    } 
    else if (op == e_edit) {
        //Expected: ./a.out -e -t/-a/-A/-y/-m/-c "new_value" sample.mp3
        if (argc != 5) {
            printf("ERROR: ./a.out : INVALID ARGUMENTS\n");
            print_usage();
            return e_failure;
        }
        if (read_and_validate_edit_args(argv, &tagInfo) == e_success) {
            if (edit_mp3_tag(&tagInfo) == e_success) {
                printf("INFO: Tag updated successfully!\n");
            } else {
                printf("ERROR: Failed to edit MP3 tag.\n");
                return e_failure;
            }
        } else {
            return e_failure;
        }
    } 
    else {
        printf("ERROR: Unsupported operation.\n");
        print_usage();
        return e_failure;
    }

    return e_success;
}

OperationType check_operation_type(char *argv[]) {
    if (strcmp(argv[1], "-v") == 0) {
        return e_view;
    } else if (strcmp(argv[1], "-e") == 0) {
        return e_edit;
    } else if (strcmp(argv[1], "--help") == 0) {
        return e_help;
    }
    return e_unsupported;
}

void print_usage(void) {
    printf("USAGE:\n");
    printf("To view please pass like:   ./a.out -v <mp3filename>\n");
    printf("To edit please pass like:   ./a.out -e -t/-a/-A/-y/-m/-c <changing_text> <mp3filename>\n");
    printf("To get help pass like:      ./a.out --help\n");
}
