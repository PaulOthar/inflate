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

static void inflate_test_compression(char* ptr, int size, compression_config* config);

static compression_config inflate_find_optimal_compression(char* ptr, int size, int allow_huffman);

//----------------------------------------------------------------------------------------------------------------

int inflate_compress(void* src, void* dest, int size){
	inflate_header empty_header = {0};
	inflate_header* header = &empty_header;

	if(dest){
		header = dest; dest = header + 1;
		header[0] = empty_header;
	}

	return inflate_compress_headless(src, dest, size, header) + sizeof(inflate_header);
}

int inflate_compress_headless(void* src, void* dest, int size, inflate_header* header){
	header->size_original = size;

	int is_lzss = header->lzss_offset && header->lzss_length;
	int is_huffman = header->huffman_units > 0;

	int defined_compression = is_lzss + (is_huffman << 1);

	int optimal_size = 0;
	if(defined_compression == 0){
		compression_config optimal = inflate_find_optimal_compression(src, size, 0);//XXX Remember to allow huffman eventually
		header->lzss_offset = optimal.offset;
		header->lzss_length = optimal.length;
		header->huffman_units = optimal.hunits;

		is_lzss = (header->lzss_offset + header->lzss_length) > 0;
		is_huffman = header->huffman_units > 0;
		defined_compression = is_lzss + (is_huffman << 1);

		optimal_size = optimal.size;
	}

	if(dest == 0){//This is most likely the user asking for a test (which we will provide)
		if(defined_compression && !optimal_size){
			compression_config header_config = {
				.offset = header->lzss_offset,
				.length = header->lzss_length,
				.huffman = header->huffman_units
			};

			inflate_test_compression(src, size, &header_config);
			optimal_size = header_config.size;
		}

		header->size_compressed = optimal_size;
		return optimal_size;
	}

	switch(defined_compression){
		case 0://No compression
			break;
		case 1://Only lzss
			optimal_size = inflate_write_lzss(src, dest, size, header->lzss_offset, header->lzss_length);
			break;
		case 2://Only huffman
			//TODO
			break;
		case 3://lzss + huffman
			//TODO
			break;
	}

	header->size_compressed = optimal_size;
	return optimal_size;
}

int inflate_compress_step(void* src, void* dest, int size, inflate_header* header){
	int is_lzss = header->lzss_offset && header->lzss_length;
	int is_huffman = header->huffman_units > 0;

	int defined_compression = is_lzss + (is_huffman << 1);

	switch(defined_compression){
		case 0://No compression
			break;
		case 1://Only lzss
			inflate_write_lzss_step(src, dest, size, header->lzss_offset, header->lzss_length, (int*)&header->size_original, (int*)&header->size_compressed);
			break;
		case 2://Only huffman
			//TODO
			break;
		case 3://lzss + huffman
			//TODO
			break;
	}

	return size - header->size_original;
}

//----------------------------------------------------------------------------------------------------------------

int inflate_decompress(void* src, void* dest){
	inflate_header* header = src; src = header + 1;

	if(!dest){ return header->size_original; }

	return inflate_decompress_headless(src, dest, header);
}

int inflate_decompress_headless(void* src, void* dest, inflate_header* header){
	int is_lzss = header->lzss_offset && header->lzss_length;
	int is_huffman = header->huffman_units > 0;

	int defined_compression = is_lzss + (is_huffman << 1);

	int decompressed_size = 0;

	switch(defined_compression){
		case 0://No compression
			break;
		case 1://Only lzss
			decompressed_size = inflate_read_lzss(src, dest, header->size_compressed, header->lzss_offset, header->lzss_length);
			break;
		case 2://Only huffman
			//TODO
			break;
		case 3://lzss + huffman
			//TODO
			break;
	}

	return decompressed_size;
}

int inflate_decompress_step(void* src, void* dest, int size, inflate_header* header){
	int is_lzss = header->lzss_offset && header->lzss_length;
	int is_huffman = header->huffman_units > 0;

	int defined_compression = is_lzss + (is_huffman << 1);

	switch(defined_compression){
		case 0://No compression
			break;
		case 1://Only lzss
			inflate_read_lzss_step(src, dest, size, header->lzss_offset, header->lzss_length, (int*)&header->size_compressed, (int*)&header->size_original);
			break;
		case 2://Only huffman
			//TODO
			break;
		case 3://lzss + huffman
			//TODO
			break;
	}

	return size - header->size_compressed;
}

inflate_header* inflate_read_header(void* src){
	return src;
}

//----------------------------------------------------------------------------------------------------------------
// Lower level
//----------------------------------------------------------------------------------------------------------------

static compression_config _compare_compression_config(compression_config* best, compression_config* attempt);

static compression_config inflate_find_optimal_compression(char* ptr, int size, int allow_huffman){
	compression_config best = {0, 0, size, size, 0, 0};
	compression_config attempt = {0, 0, size, size, 0, 0};

	for(int i = 1; i < 8; i++){
		attempt.huffman = allow_huffman; attempt.length = i; attempt.offset = 8 - i;
		inflate_test_compression(ptr, size, &attempt);
		best = _compare_compression_config(&best, &attempt);
	}

	for(int i = 1; i < 16; i++){
		attempt.huffman = allow_huffman; attempt.length = i; attempt.offset = 16 - i;
		inflate_test_compression(ptr, size, &attempt);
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
		result += lunit.is_symbol ? 1 : lzss_minimum;
	}

	result += (lunits_count + 7) >> 3;
	style->lunits = lunits_count;
	style->size = result;
}

static void inflate_test_compression(char* ptr, int size, compression_config* config){
	if(!config->huffman){ _test_compression_lzss(ptr, size, config); return; }

	int offset = config->offset;
	int length = config->length;
	int block_size = (offset + length + 7) >> 3;

	int result = 0;

	inflate_lzss_unit lunits[size]; int lunits_count = 0;
	for(int i = 0; i < size;){
		inflate_lzss_unit* lunit = &lunits[lunits_count++];
		i += inflate_lzss_compress(ptr, size, i, lunit, offset, length, block_size);
		result += lunit->data ? 1 : block_size;
	}
	result += (lunits_count + 7) >> 3;
	config->lunits = lunits_count;
	config->size = result;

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

	config->huffman = result;
	config->hunits = unique_count;
}
