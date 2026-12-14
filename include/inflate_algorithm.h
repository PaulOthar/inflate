#ifndef INFLATE_ALGORITHM
#define INFLATE_ALGORITHM

/**
 * Compresses a source into a destination with LZSS
 * @fn int inflate_write_lzss(void*, void*, int, int, int)
 * @param src Source buffer to be compressed
 * @param dest Destination buffer (should have enough space for storage)
 * @param size Size of the source in bytes
 * @param lzss_offset How far can should the LZSS stretch to find words
 * @param lzss_length How long LZSS words could be
 * @return Bytes written
 */
int inflate_write_lzss(void* src, void* dest, int size, int lzss_offset, int lzss_length);

/**
 * Compresses a source into a destination with LZSS, 8 blocks at time
 * @fn int inflate_write_lzss_step(void*, void*, int, int, int, int*, int*)
 * @param src Source buffer to be compressed
 * @param dest Destination buffer (should have enough space for storage)
 * @param size Size of the source in bytes
 * @param lzss_offset How far can should the LZSS stretch to find words
 * @param lzss_length How long LZSS words could be
 * @param src_index Index of the current symbol we are compressing
 * @param dest_index Index of the next free slot
 * @return How many bytes remains to be compressed
 */
int inflate_write_lzss_step(void* src, void* dest, int size, int lzss_offset, int lzss_length, int* src_index, int* dest_index);

/**
 * Runs a compression simulation, in order to measure the size of the output.
 * @fn int inflate_test_compression_lzss(void*, int, int, int)
 * @param src Source buffer to be compressed
 * @param size Size of the source in bytes
 * @param lzss_offset How far can should the LZSS stretch to find words
 * @param lzss_length How long LZSS words could be
 * @return How many bytes are needed to store the result
 */
int inflate_test_compression_lzss(void* src, int size, int lzss_offset, int lzss_length);

/**
 * Decompresses a source into a destination with LZSS
 * @fn int inflate_read_lzss(void*, void*, int, int, int)
 * @param src Source buffer of compressed data
 * @param dest Destination buffer (should have enough space for storage)
 * @param size Size of the source in bytes (compressed, as it is)
 * @param lzss_offset How far can should the LZSS stretch to find words
 * @param lzss_length How long LZSS words could be
 * @return Bytes written
 */
int inflate_read_lzss(void* src, void* dest, int size, int lzss_offset, int lzss_length);

/**
 * Decompresses a source into a destination with LZSS, 8 blocks at time
 * @fn int inflate_read_lzss_step(void*, void*, int, int, int, int*, int*)
 * @param src Source buffer of compressed data
 * @param dest Destination buffer (should have enough space for storage)
 * @param size Size of the source in bytes (compressed, as it is)
 * @param lzss_offset How far can should the LZSS stretch to find words
 * @param lzss_length How long LZSS words could be
 * @param src_index Index of the current block we are decompressing
 * @param dest_index Index of the next free slot
 * @return How many bytes remains to be decompressed
 */
int inflate_read_lzss_step(void* src, void* dest, int size, int lzss_offset, int lzss_length, int* src_index, int* dest_index);

//--------------------------------------------------------------------------------------------------------------
// Lower level
//--------------------------------------------------------------------------------------------------------------

typedef struct{
	char data;
	int is_symbol;

	int offset;
	int size;
}inflate_lzss_unit;

int inflate_lzss_compress(char* ptr, int size, int index, inflate_lzss_unit* unit, int offset_bits, int length_bits, int length_minimum);

int inflate_lzss_decompress(char* ptr, int index, inflate_lzss_unit* unit);

int inflate_compare_equals_lzss(inflate_lzss_unit* a, inflate_lzss_unit* b);

//--------------------------------------------------------------------------------------------------------------

typedef struct{
	void* data;
	int frequency;
	int code;
	int code_length;
}inflate_huffman_unit;

int inflate_huffman_build_tree(char* ptr, int size, inflate_huffman_unit* slots);

int inflate_huffman_build_tree_lzss(inflate_lzss_unit* ptr, int size, inflate_huffman_unit* slots);

int inflate_huffman_canonize(inflate_huffman_unit* slots, int count);

//--------------------------------------------------------------------------------------------------------------

int inflate_util_count_unique(void* ptr, int size);

int inflate_util_count_unique_lzss(inflate_lzss_unit* ptr, int size);

#endif
