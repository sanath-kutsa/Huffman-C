#include "huffman.h"

#include <stdio.h>
#include <string.h>

#define PATH_BUFFER_SIZE 1024U

static int read_path(const char *prompt, char path[PATH_BUFFER_SIZE])
{
    size_t length;

    printf("%s", prompt);
    if (fgets(path, (int)PATH_BUFFER_SIZE, stdin) == NULL) {
        return -1;
    }

    length = strlen(path);
    if (length > 0U && path[length - 1U] == '\n') {
        path[length - 1U] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard the rest of an overlong input line. */
        }
    }

    if (path[0] == '\0') {
        fprintf(stderr, "Error: path cannot be empty.\n");
        return -1;
    }
    return 0;
}

int main(void)
{
    char input_path[PATH_BUFFER_SIZE];
    char output_path[PATH_BUFFER_SIZE];
    char choice[16];

    puts("==================================");
    puts("          HUFFMAN-C");
    puts("   Lossless File Compression");
    puts("==================================");

    for (;;) {
        puts("\n1. Compress a file");
        puts("2. Decompress a .huf file");
        puts("0. Exit");
        printf("Choose an option: ");

        if (fgets(choice, sizeof(choice), stdin) == NULL) {
            break;
        }

        if (strcmp(choice, "0\n") == 0 || strcmp(choice, "0") == 0) {
            puts("Goodbye!");
            return 0;
        }

        if (strcmp(choice, "1\n") != 0 && strcmp(choice, "1") != 0 &&
            strcmp(choice, "2\n") != 0 && strcmp(choice, "2") != 0) {
            puts("Invalid option. Please choose 0, 1, or 2.");
            continue;
        }

        if (read_path("Input file path: ", input_path) != 0 ||
            read_path("Output file path: ", output_path) != 0) {
            puts("Could not read file paths.");
            continue;
        }

        if (choice[0] == '1') {
            if (huffman_compress(input_path, output_path) == 0) {
                printf("Compression successful: %s\n", output_path);
            } else {
                puts("Compression failed. See the error above.");
            }
        } else {
            if (huffman_decompress(input_path, output_path) == 0) {
                printf("Decompression successful: %s\n", output_path);
            } else {
                puts("Decompression failed. See the error above.");
            }
        }
    }

    return 0;
}
