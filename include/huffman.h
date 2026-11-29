#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdint.h>

/*
 * Compresses input_path into output_path using Huffman coding.
 * Returns 0 on success and -1 on failure.
 */
int huffman_compress(const char *input_path, const char *output_path);

/*
 * Decompresses a file produced by huffman_compress().
 * Returns 0 on success and -1 on failure.
 */
int huffman_decompress(const char *input_path, const char *output_path);

#endif
