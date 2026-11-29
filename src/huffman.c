#include "huffman.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SYMBOL_COUNT 256U
#define MAX_NODES (2U * SYMBOL_COUNT - 1U)
#define HEADER_MAGIC "HUF1"
#define HEADER_MAGIC_SIZE 4U

typedef struct HuffmanNode {
    uint64_t frequency;
    int symbol;
    unsigned int min_symbol;
    struct HuffmanNode *left;
    struct HuffmanNode *right;
} HuffmanNode;

typedef struct {
    HuffmanNode *items[MAX_NODES];
    size_t size;
} MinHeap;

typedef struct {
    FILE *file;
    unsigned char buffer;
    unsigned int bit_count;
} BitWriter;

typedef struct {
    FILE *file;
    unsigned char buffer;
    unsigned int bits_left;
} BitReader;

static int is_leaf(const HuffmanNode *node)
{
    return node != NULL && node->left == NULL && node->right == NULL;
}

static int node_less(const HuffmanNode *a, const HuffmanNode *b)
{
    if (a->frequency != b->frequency) {
        return a->frequency < b->frequency;
    }
    return a->min_symbol < b->min_symbol;
}

static void heap_push(MinHeap *heap, HuffmanNode *node)
{
    size_t index = heap->size++;

    while (index > 0U) {
        size_t parent = (index - 1U) / 2U;
        if (!node_less(node, heap->items[parent])) {
            break;
        }
        heap->items[index] = heap->items[parent];
        index = parent;
    }
    heap->items[index] = node;
}

static HuffmanNode *heap_pop(MinHeap *heap)
{
    HuffmanNode *minimum;
    HuffmanNode *last;
    size_t index = 0U;

    if (heap->size == 0U) {
        return NULL;
    }

    minimum = heap->items[0];
    last = heap->items[--heap->size];

    if (heap->size == 0U) {
        return minimum;
    }

    while (1) {
        size_t left = index * 2U + 1U;
        size_t right = left + 1U;
        size_t smallest;

        if (left >= heap->size) {
            break;
        }

        smallest = left;
        if (right < heap->size &&
            node_less(heap->items[right], heap->items[left])) {
            smallest = right;
        }

        if (!node_less(heap->items[smallest], last)) {
            break;
        }

        heap->items[index] = heap->items[smallest];
        index = smallest;
    }

    heap->items[index] = last;
    return minimum;
}

static HuffmanNode *build_tree(const uint64_t frequencies[SYMBOL_COUNT],
                               HuffmanNode nodes[MAX_NODES],
                               size_t *node_count)
{
    MinHeap heap = {{NULL}, 0U};
    size_t i;

    *node_count = 0U;

    for (i = 0U; i < SYMBOL_COUNT; ++i) {
        if (frequencies[i] != 0U) {
            HuffmanNode *node = &nodes[(*node_count)++];
            node->frequency = frequencies[i];
            node->symbol = (int)i;
            node->min_symbol = (unsigned int)i;
            node->left = NULL;
            node->right = NULL;
            heap_push(&heap, node);
        }
    }

    if (heap.size == 0U) {
        return NULL;
    }

    while (heap.size > 1U) {
        HuffmanNode *left = heap_pop(&heap);
        HuffmanNode *right = heap_pop(&heap);
        HuffmanNode *parent = &nodes[(*node_count)++];

        if (UINT64_MAX - left->frequency < right->frequency) {
            return NULL;
        }

        parent->frequency = left->frequency + right->frequency;
        parent->symbol = -1;
        parent->min_symbol = left->min_symbol < right->min_symbol
                                 ? left->min_symbol
                                 : right->min_symbol;
        parent->left = left;
        parent->right = right;
        heap_push(&heap, parent);
    }

    return heap_pop(&heap);
}

static int write_u64_le(FILE *file, uint64_t value)
{
    unsigned int i;
    for (i = 0U; i < 8U; ++i) {
        if (fputc((int)(value & 0xFFU), file) == EOF) {
            return -1;
        }
        value >>= 8U;
    }
    return 0;
}

static int read_u64_le(FILE *file, uint64_t *value)
{
    unsigned int i;
    uint64_t result = 0U;

    for (i = 0U; i < 8U; ++i) {
        int byte = fgetc(file);
        if (byte == EOF) {
            return -1;
        }
        result |= (uint64_t)(unsigned char)byte << (i * 8U);
    }

    *value = result;
    return 0;
}

static int bit_writer_write(BitWriter *writer, unsigned int bit)
{
    writer->buffer = (unsigned char)((writer->buffer << 1U) | (bit & 1U));
    ++writer->bit_count;

    if (writer->bit_count == 8U) {
        if (fputc((int)writer->buffer, writer->file) == EOF) {
            return -1;
        }
        writer->buffer = 0U;
        writer->bit_count = 0U;
    }
    return 0;
}

static int bit_writer_flush(BitWriter *writer)
{
    if (writer->bit_count > 0U) {
        writer->buffer = (unsigned char)(writer->buffer
                                         << (8U - writer->bit_count));
        if (fputc((int)writer->buffer, writer->file) == EOF) {
            return -1;
        }
        writer->buffer = 0U;
        writer->bit_count = 0U;
    }
    return 0;
}

static int bit_reader_read(BitReader *reader, unsigned int *bit)
{
    if (reader->bits_left == 0U) {
        int byte = fgetc(reader->file);
        if (byte == EOF) {
            return -1;
        }
        reader->buffer = (unsigned char)byte;
        reader->bits_left = 8U;
    }

    *bit = (unsigned int)((reader->buffer >> (reader->bits_left - 1U)) & 1U);
    --reader->bits_left;
    return 0;
}

static int build_codes(const HuffmanNode *node, unsigned char path[SYMBOL_COUNT],
                       unsigned int depth,
                       unsigned char codes[SYMBOL_COUNT][SYMBOL_COUNT],
                       unsigned int lengths[SYMBOL_COUNT])
{
    if (node == NULL) {
        return 0;
    }

    if (is_leaf(node)) {
        unsigned int length = depth == 0U ? 1U : depth;
        unsigned int i;

        lengths[(unsigned int)node->symbol] = length;
        if (depth == 0U) {
            codes[(unsigned int)node->symbol][0] = 0U;
        } else {
            for (i = 0U; i < depth; ++i) {
                codes[(unsigned int)node->symbol][i] = path[i];
            }
        }
        return 0;
    }

    if (depth >= SYMBOL_COUNT - 1U) {
        return -1;
    }

    path[depth] = 0U;
    if (build_codes(node->left, path, depth + 1U, codes, lengths) != 0) {
        return -1;
    }

    path[depth] = 1U;
    return build_codes(node->right, path, depth + 1U, codes, lengths);
}

static void free_tree(HuffmanNode *root)
{
    /* Nodes live in a caller-owned fixed array; no individual allocation. */
    (void)root;
}

int huffman_compress(const char *input_path, const char *output_path)
{
    FILE *input = NULL;
    FILE *output = NULL;
    uint64_t frequencies[SYMBOL_COUNT] = {0U};
    unsigned char path[SYMBOL_COUNT] = {0U};
    unsigned char codes[SYMBOL_COUNT][SYMBOL_COUNT] = {{0U}};
    unsigned int lengths[SYMBOL_COUNT] = {0U};
    HuffmanNode nodes[MAX_NODES];
    size_t node_count = 0U;
    HuffmanNode *root;
    BitWriter writer;
    int byte;
    size_t i;
    int result = -1;

    if (input_path == NULL || output_path == NULL ||
        strcmp(input_path, output_path) == 0) {
        fprintf(stderr, "Error: input and output paths must be different.\n");
        return -1;
    }

    input = fopen(input_path, "rb");
    if (input == NULL) {
        perror("Could not open input file");
        goto cleanup;
    }

    while ((byte = fgetc(input)) != EOF) {
        unsigned int symbol = (unsigned int)(unsigned char)byte;
        if (frequencies[symbol] == UINT64_MAX) {
            fprintf(stderr, "Error: input file is too large.\n");
            goto cleanup;
        }
        ++frequencies[symbol];
    }
    if (ferror(input) != 0) {
        perror("Could not read input file");
        goto cleanup;
    }

    root = build_tree(frequencies, nodes, &node_count);
    if (root != NULL &&
        build_codes(root, path, 0U, codes, lengths) != 0) {
        fprintf(stderr, "Error: could not generate Huffman codes.\n");
        goto cleanup;
    }

    if (fseek(input, 0L, SEEK_SET) != 0) {
        perror("Could not rewind input file");
        goto cleanup;
    }

    output = fopen(output_path, "wb");
    if (output == NULL) {
        perror("Could not create output file");
        goto cleanup;
    }

    if (fwrite(HEADER_MAGIC, 1U, HEADER_MAGIC_SIZE, output) !=
        HEADER_MAGIC_SIZE) {
        perror("Could not write file header");
        goto cleanup;
    }

    {
        uint64_t original_size = 0U;
        for (i = 0U; i < SYMBOL_COUNT; ++i) {
            if (UINT64_MAX - original_size < frequencies[i]) {
                fprintf(stderr, "Error: input size overflow.\n");
                goto cleanup;
            }
            original_size += frequencies[i];
        }
        if (write_u64_le(output, original_size) != 0) {
            perror("Could not write original size");
            goto cleanup;
        }
    }

    for (i = 0U; i < SYMBOL_COUNT; ++i) {
        if (write_u64_le(output, frequencies[i]) != 0) {
            perror("Could not write frequency table");
            goto cleanup;
        }
    }

    writer.file = output;
    writer.buffer = 0U;
    writer.bit_count = 0U;

    while ((byte = fgetc(input)) != EOF) {
        unsigned int symbol = (unsigned int)(unsigned char)byte;
        unsigned int j;
        for (j = 0U; j < lengths[symbol]; ++j) {
            if (bit_writer_write(&writer, codes[symbol][j]) != 0) {
                perror("Could not write compressed data");
                goto cleanup;
            }
        }
    }

    if (ferror(input) != 0 || bit_writer_flush(&writer) != 0) {
        perror("Could not finish compressed data");
        goto cleanup;
    }

    if (fclose(output) != 0) {
        output = NULL;
        perror("Could not close output file");
        goto cleanup;
    }
    output = NULL;
    result = 0;

cleanup:
    if (input != NULL) {
        fclose(input);
    }
    if (output != NULL) {
        fclose(output);
    }
    if (result != 0) {
        remove(output_path);
    }
    free_tree(NULL);
    return result;
}

int huffman_decompress(const char *input_path, const char *output_path)
{
    FILE *input = NULL;
    FILE *output = NULL;
    unsigned char magic[HEADER_MAGIC_SIZE];
    uint64_t original_size;
    uint64_t frequencies[SYMBOL_COUNT] = {0U};
    uint64_t frequency_sum = 0U;
    HuffmanNode nodes[MAX_NODES];
    size_t node_count = 0U;
    HuffmanNode *root;
    BitReader reader;
    uint64_t produced;
    size_t i;
    int result = -1;

    if (input_path == NULL || output_path == NULL ||
        strcmp(input_path, output_path) == 0) {
        fprintf(stderr, "Error: input and output paths must be different.\n");
        return -1;
    }

    input = fopen(input_path, "rb");
    if (input == NULL) {
        perror("Could not open compressed file");
        goto cleanup;
    }

    if (fread(magic, 1U, HEADER_MAGIC_SIZE, input) != HEADER_MAGIC_SIZE ||
        memcmp(magic, HEADER_MAGIC, HEADER_MAGIC_SIZE) != 0) {
        fprintf(stderr, "Error: invalid or unsupported .huf file.\n");
        goto cleanup;
    }

    if (read_u64_le(input, &original_size) != 0) {
        fprintf(stderr, "Error: incomplete file header.\n");
        goto cleanup;
    }

    for (i = 0U; i < SYMBOL_COUNT; ++i) {
        if (read_u64_le(input, &frequencies[i]) != 0) {
            fprintf(stderr, "Error: incomplete frequency table.\n");
            goto cleanup;
        }
        if (UINT64_MAX - frequency_sum < frequencies[i]) {
            fprintf(stderr, "Error: invalid frequency table.\n");
            goto cleanup;
        }
        frequency_sum += frequencies[i];
    }

    if (frequency_sum != original_size) {
        fprintf(stderr, "Error: inconsistent file header.\n");
        goto cleanup;
    }

    root = build_tree(frequencies, nodes, &node_count);
    if (original_size > 0U && root == NULL) {
        fprintf(stderr, "Error: could not reconstruct Huffman tree.\n");
        goto cleanup;
    }

    output = fopen(output_path, "wb");
    if (output == NULL) {
        perror("Could not create output file");
        goto cleanup;
    }

    if (original_size == 0U) {
        result = 0;
        goto close_success;
    }

    reader.file = input;
    reader.buffer = 0U;
    reader.bits_left = 0U;

    if (is_leaf(root)) {
        unsigned int symbol = (unsigned int)root->symbol;
        for (produced = 0U; produced < original_size; ++produced) {
            if (fputc((int)symbol, output) == EOF) {
                perror("Could not write decompressed data");
                goto cleanup;
            }
        }
    } else {
        for (produced = 0U; produced < original_size; ++produced) {
            HuffmanNode *current = root;
            while (!is_leaf(current)) {
                unsigned int bit;
                if (bit_reader_read(&reader, &bit) != 0) {
                    fprintf(stderr, "Error: compressed data is truncated.\n");
                    goto cleanup;
                }
                current = bit == 0U ? current->left : current->right;
                if (current == NULL) {
                    fprintf(stderr, "Error: invalid Huffman bitstream.\n");
                    goto cleanup;
                }
            }
            if (fputc(current->symbol, output) == EOF) {
                perror("Could not write decompressed data");
                goto cleanup;
            }
        }
    }

close_success:
    if (fclose(output) != 0) {
        output = NULL;
        perror("Could not close output file");
        goto cleanup;
    }
    output = NULL;
    result = 0;

cleanup:
    if (input != NULL) {
        fclose(input);
    }
    if (output != NULL) {
        fclose(output);
    }
    if (result != 0) {
        remove(output_path);
    }
    return result;
}
