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
 * Attempt to compress the specified data with the most optimal configuration.
 * It writes the header in the few first bytes of the destination buffer.
 * If the destination is set to null, it will return just how many bytes it needs to store the result.
 * Returns 0 if it could not be compressed.
 * @fn int inflate_compress(void*, void*, int)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @return Size of the compressed data
 */
int inflate_compress(void* src, void* dest, int size);

/**
 * Attempts to compress the specified data with the specified configuration.
 * It does NOT write a header in the destination.
 * If the fields in the header pertaining lzss and huffman are set to 0,
 * it will try to find the most optimal configuration, and rewrite the header.
 * If the destination is set to null, it will return just how many bytes it needs to store the result.
 * Returns 0 if it could not be compressed.
 * @fn int inflate_compress_headless(void*, void*, int, inflate_header*)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @param header Desired configuration + resulting specs holder
 * @return Size of the compressed data
 */
int inflate_compress_headless(void* src, void* dest, int size, inflate_header* header);

/**
 * Attempts to compress a few blocks of data from the source, with specified configuration.
 * Mutates both compressed and original sizes within the header, so both must be initialized with 0.
 * @fn int inflate_compress_step(void*, void*, int, inflate_header*)
 * @param src Pointer to the binary data to be compressed
 * @param dest Pointer to the destination memory
 * @param size Size of the data to be compressed
 * @param header Configuration to be used in the compression (Mutates sizes)
 * @return Size of the remaining bytes to be compressed
 */
int inflate_compress_step(void* src, void* dest, int size, inflate_header* header);

/**
 * Attempts to decompress the specified data.
 * It expects a header to be stored in the start of the buffer.
 * If the destination is set to null, it will return just how many bytes it needs to store the result.
 * Returns 0 if it could not be compressed.
 * @fn int inflate_decompress(void*, void*)
 * @param src Pointer to the binary data to be decompressed
 * @param dest Pointer to the destination memory
 * @return Size of the decompressed data
 */
int inflate_decompress(void* src, void* dest);

/**
 * Attempts to decompress the specified data with the specified configuration.
 * It does NOT expect a header to be present in the start of the buffer.
 * If the destination is set to null, it will return just how many bytes it needs to store the result.
 * Returns 0 if it could not be compressed.
 * @fn int inflate_decompress_headless(void*, void*, inflate_header*)
 * @param src Pointer to the binary data to be decompressed
 * @param dest Pointer to the destination memory
 * @param header Configuration to be used in the decompression (including sizes)
 * @return Size of the decompressed data
 */
int inflate_decompress_headless(void* src, void* dest, inflate_header* header);

/**
 * Attempts to decompress a few blocks of data from the compressed source, with specified configuration.
 * It does NOT expect a header to be present in the start of the buffer.
 * Mutates both compressed and original sizes within the header, so both must be initialized with 0.
 * @fn int inflate_decompress_step(void*, void*, int, inflate_header*)
 * @param src Pointer to the binary data to be decompressed
 * @param dest Pointer to the destination memory
 * @param size Size of the compressed data in bytes
 * @param header Configuration to be used in the decompression (Mutates sizes)
 * @return Size of the remaining bytes to be decompressed
 */
int inflate_decompress_step(void* src, void* dest, int size, inflate_header* header);

/**
 * Allows the reading of a compressed block header.
 * @fn inflate_header inflate_read_header*(void*)
 * @param src Pointer to the compressed binary data
 * @return Pointer to the header
 */
inflate_header* inflate_read_header(void* src);

#endif
