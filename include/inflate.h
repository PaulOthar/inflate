#ifndef INFLATE
#define INFLATE

#include <stdint.h>

typedef struct{
	uint32_t lzss_offset : 5;
	uint32_t lzss_length : 5;
	uint32_t huffman_units : 22;

	uint32_t size_original;
	uint32_t size_compressed;
}inflate_header;

/**
 * Finds the most optimal size, that being: (no compression | just LZSS | LZSS + Huffman) + header size.
 * @fn int inflate_calculate_optimal_size(void*, int)
 * @param src Pointer to the binary data
 * @param size Size of the data to be compressed
 * @return Size of the most optimal compression (header included)
 */
int inflate_calculate_optimal_size(void* src, int size);

/**
 * Compresses with specific constraints. Does not attempt to find the most optimal option.
 * @fn int inflate_compress_constrained(void*, void*, int, int, int)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @param lzss_offset How far the LZSS can go for offsets
 * @param lzss_length How many bytes the LZSS can copy in one symbol
 * @return Size of the compressed data
 */
int inflate_compress_constrained(void* src, void* dest, int size, int lzss_offset, int lzss_length);

/**
 * Attempts compression with just basic LZSS. It does try to find the most optimal LZSS configuration. (Slower than constrained)
 * @fn int inflate_compress_simplified(void*, void*, int)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @return Size of the compressed data
 */
int inflate_compress_simplified(void* src, void* dest, int size);

/**
 * Attempts compression with LZSS and Huffman. It does try to find the most optimal configuration overall. (Slowest version)
 * @fn int inflate_compress_complete(void*, void*, int)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @return Size of the compressed data
 */
int inflate_compress_complete(void* src, void* dest, int size);

/**
 * Allows the reading of a compressed block header.
 * @fn inflate_header inflate_read_header*(void*)
 * @param src Pointer to the compressed binary data
 * @return Pointer to the header
 */
inflate_header* inflate_read_header(void* src);

/**
 * Attempts decompression of the source binary with specific constraints.
 * @fn int inflate_decompress_constrained(void*, void*, inflate_header*)
 * @param src Pointer to the binary data to be decompressed
 * @param dest Pointer to the destination memory
 * @param constraints
 * @return Size of the decompressed data
 */
int inflate_decompress_constrained(void* src, void* dest, inflate_header* constraints);

/**
 * Attempts decompression of the source binary.
 * @fn int inflate_decompress(void*, void*)
 * @param src Pointer to the binary data to be decompressed
 * @param dest Pointer to the destination memory
 * @return Size of the decompressed data
 */
int inflate_decompress(void* src, void* dest);

#endif
