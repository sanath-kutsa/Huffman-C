# Huffman-C

A modular, command-line **lossless file compression and decompression tool** written in C. Huffman-C analyzes byte frequencies, constructs a Huffman tree, and represents frequently occurring bytes with shorter bit sequences.

## Features

- Lossless compression and decompression of arbitrary binary files
- Huffman tree construction using a min-heap priority queue
- Canonical byte-frequency table stored in a custom `.huf` file header
- Bit-level input and output (eight encoded bits per output byte)
- Handles empty files, single-symbol files, and all 256 possible byte values
- Input validation and basic detection of malformed or truncated archives
- Modular source layout and automated round-trip tests

## Project structure

```text
Huffman-C/
├── include/
│   └── huffman.h
├── src/
│   ├── huffman.c
│   └── main.c
├── tests/
│   └── test_huffman.c
├── .gitignore
├── Makefile
├── LICENSE
└── README.md
```

## Build

Requires a C compiler with C11 support (GCC or Clang) and Make.

### Using Make

```bash
make
```

Run the program:

```bash
make run
```

Run the test suite:

```bash
make test
```

Clean generated executables:

```bash
make clean
```

### Compile directly with GCC

From the repository root:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -O2 -Iinclude src/main.c src/huffman.c -o huffman
```

On Windows PowerShell, run the executable with:

```powershell
.\huffman.exe
```

## Usage

Start the program and select an operation:

1. **Compress a file** — provide the source file path and the destination `.huf` path.
2. **Decompress a file** — provide a Huffman-C `.huf` archive and the destination path.
0. **Exit** — close the application.

Example:

```text
Input file path: sample.txt
Output file path: sample.huf
Compression successful: sample.huf
```

Then decompress `sample.huf` into a new file and compare it with the original. The restored file should be byte-for-byte identical.

## Archive format

The current `.huf` format stores:

| Field | Size | Description |
|---|---:|---|
| Magic signature | 4 bytes | ASCII `HUF1` identifier |
| Original size | 8 bytes | Original file size as an unsigned 64-bit little-endian integer |
| Frequency table | 2,048 bytes | 256 unsigned 64-bit little-endian byte frequencies |
| Encoded payload | Variable | Huffman code bits, packed most-significant-bit first |

The decoder rebuilds the same Huffman tree from the frequency table. The original size tells it exactly how many decoded bytes to write; unused padding bits in the final payload byte are ignored.

The frequency-table format is intentionally straightforward and self-contained. For very small files, its fixed header can be larger than the original input; compression ratio depends on the input data.

## Core concepts

- Greedy algorithms and Huffman coding
- Binary trees and priority queues
- Frequency analysis and byte-oriented file processing
- Bitwise operations and bit packing
- Binary file formats and serialization
- Modular C programming and automated testing

## Tests

The test suite checks compression/decompression round trips for:
- Text input
- Repeated instances of a single byte
- All 256 possible byte values
- An empty file

A successful round trip means the decompressed output matches the original input byte for byte.

## Limitations

- This is a learning-oriented implementation of a custom archive format, not a replacement for production archivers.
- The archive stores a fixed 2,048-byte frequency table, which adds overhead for small files.
- The format currently has no checksum or authentication mechanism.
- Input and output paths must be different.

## License

Released under the MIT License. See [LICENSE](LICENSE).
