#include "inflate.h"

#include "inflate_algorithm.h"

typedef struct{
	uint32_t offset;
	uint32_t length;
	uint32_t huffman;

	uint32_t size;

	uint32_t lunits;
	uint32_t hunits;
}compression_config;

static compression_config inflate_find_optimal_compression(char* ptr, int size, int allow_huffman);

//----------------------------------------------------------------------------------------------------------------

int inflate_calculate_optimal_size(void* src, int size){
	compression_config optimal = inflate_find_optimal_compression(src, size, 0);
	if(!optimal.lunits){ return 0; }
	int result = optimal.huffman ? optimal.huffman : optimal.size;
	result += sizeof(inflate_header);
	return result;
}

//----------------------------------------------------------------------------------------------------------------

int inflate_compress_simplified(void* src, void* dest, int size){
	compression_config optimal = inflate_find_optimal_compression(src, size, 0);

	if(optimal.lunits){
		return inflate_compress_constrained(src, dest, size, optimal.offset, optimal.length);
	}
	else{//Any attempt of compression at this point would render a inefficient result
		//TODO
	}

	return 0;
}

int inflate_compress_complete(void* src, void* dest, int size){
	compression_config optimal = inflate_find_optimal_compression(src, size, 1);

	if(optimal.huffman){
		//TODO
	}
	else if(optimal.lunits){
		return inflate_compress_constrained(src, dest, size, optimal.offset, optimal.length);
	}
	else{//Any attempt of compression at this point would render a inefficient result
		//TODO
	}

	return 0;
}

//----------------------------------------------------------------------------------------------------------------

int inflate_compress_constrained(void* src, void* dest, int size, int offset, int length){
	inflate_header* header = dest;
	dest = header + 1;

	int bytes_written = inflate_write_lzss(src, dest, size, offset, length);

	header->lzss_offset = offset;
	header->lzss_length = length;
	header->huffman_units = 0;
	header->size_compressed = bytes_written;
	header->size_original = size;

	return bytes_written + sizeof(inflate_header);
}

//----------------------------------------------------------------------------------------------------------------

inflate_header* inflate_read_header(void* src){
	return src;
}

int inflate_decompress_constrained(void* src, void* dest, inflate_header* constraints){
	if(!constraints->huffman_units){
		return inflate_read_lzss(src, dest, constraints->size_compressed, constraints->lzss_offset, constraints->lzss_length);
	}

	return 0;
}

int inflate_decompress(void* src, void* dest){
	inflate_header* header = inflate_read_header(src);
	src = header + 1;

	return inflate_decompress_constrained(src, dest, header);
}

//----------------------------------------------------------------------------------------------------------------
// Lower level
//----------------------------------------------------------------------------------------------------------------

static void _test_compression(char* ptr, int size, compression_config* style);
static compression_config _compare_compression_config(compression_config* best, compression_config* attempt);

static compression_config inflate_find_optimal_compression(char* ptr, int size, int allow_huffman){
	compression_config best = {0, 0, size, size, 0, 0};
	compression_config attempt = {0, 0, size, size, 0, 0};

	for(int i = 1; i < 8; i++){
		attempt.huffman = allow_huffman; attempt.length = i; attempt.offset = 8 - i;
		_test_compression(ptr, size, &attempt);
		best = _compare_compression_config(&best, &attempt);
	}

	for(int i = 1; i < 16; i++){
		attempt.huffman = allow_huffman; attempt.length = i; attempt.offset = 16 - i;
		_test_compression(ptr, size, &attempt);
		best = _compare_compression_config(&best, &attempt);
	}

	if(best.huffman >= best.size){
		best.huffman = 0;
		best.hunits = 0;
	}

	return best;
}

//----------------------------------------------------------------------------------------------------------------

static compression_config _compare_compression_config(compression_config* best, compression_config* attempt){
//	printf("[%d %d] -> [%d] / [%d]\n", attempt->offset, attempt->length, attempt->size, attempt->huffman);
	uint32_t best_best = best->huffman && best->size > best->huffman ? best->huffman : best->size;
	uint32_t attempt_best = attempt->huffman && attempt->size > attempt->huffman ? attempt->huffman : attempt->size;

	return ((best_best < attempt_best) ? best[0] : attempt[0]);
}

static void _test_compression_lzss(char* ptr, int size, compression_config* style){
	int offset = style->offset, length = style->length;
	int result = 0, lunits_count = 0;

	inflate_lzss_unit lunit;

	int lzss_minimum = (style->offset + style->length + 7) >> 3;//Calculate how many bytes this thing occupies

	for(int i = 0; i < size; lunits_count++){
		i += inflate_lzss_compress(ptr, size, i, &lunit, offset, length, lzss_minimum);
		result += lunit.data ? 1 : lzss_minimum;
	}

	result += (lunits_count + 7) >> 3;
	style->lunits = lunits_count;
	style->size = result;
}

static void _test_compression(char* ptr, int size, compression_config* style){
	if(!style->huffman){ _test_compression_lzss(ptr, size, style); return; }

	int offset = style->offset;
	int length = style->length;
	int block_size = (offset + length + 7) >> 3;

	int result = 0;

	inflate_lzss_unit lunits[size]; int lunits_count = 0;
	for(int i = 0; i < size;){
		inflate_lzss_unit* lunit = &lunits[lunits_count++];
		i += inflate_lzss_compress(ptr, size, i, lunit, offset, length, block_size);
		result += lunit->data ? 1 : block_size;
	}
	result += (lunits_count + 7) >> 3;
	style->lunits = lunits_count;
	style->size = result;

	int unique_count = inflate_util_count_unique_lzss(lunits, lunits_count);
	inflate_huffman_unit hunits[unique_count];
	inflate_huffman_build_tree_lzss(lunits, lunits_count, hunits);

	int tree_cost = 0;
	int data_cost = 0;

	for(int i = 0; i < unique_count; i++){
		data_cost += hunits[i].frequency * hunits[i].code_length;
		inflate_lzss_unit* lunit = (inflate_lzss_unit*)hunits[i].data;
		tree_cost += (lunit->data ? 1 : block_size) + 1;
	}

	data_cost = (data_cost + 7) >> 3;
	result = tree_cost + data_cost;

	style->huffman = result;
	style->hunits = unique_count;
}
