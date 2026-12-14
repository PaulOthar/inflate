#include "inflate_algorithm.h"

#include <stdint.h>
#include "../inflate_utils.h"

static int _write_lzss_block(void* src, uint8_t* dest, int size, int lzss_offset, int lzss_length, int block_size, int* src_index, int* dest_index){
	int i = src_index[0];
	int pushed = dest_index[0];

	uint8_t* head = &dest[pushed++]; head[0] = 0;

	for(int blocks = 0; blocks < 8 && i < size; blocks++){
		inflate_lzss_unit lunit;
		i += inflate_lzss_compress(src, size, i, &lunit, lzss_offset, lzss_length, block_size);

		if(lunit.is_symbol){//If this is a symbol, just push said symbol
			dest[pushed++] = lunit.data;
			continue;
		}

		//If it reached here, then it is a logic block
		head[0] |= 1 << blocks;//put the bit signaling this is a logic block

		//fetch the address we will use, and initialize it
		uint8_t* offsetted = &dest[pushed]; pushed += block_size;
		for(int l = 0; l < block_size; l++){ offsetted[l] = 0; }

		int offset_value = lunit.offset - 1;
		int bits_written = inflate_write_bits(offsetted, lzss_offset, 0, offset_value);//Write offset

		//If we consider 2 to be the bare minimum, then it will only record the ocurrence at 3 or higher
		//Meaning that anything below 3 is impossible, therefore the length should be recorded as X - 3
		int length_value = lunit.size - block_size - 1;
		inflate_write_bits(offsetted, lzss_length, bits_written, length_value);//Write length's value after offset
	}

	src_index[0] = i;
	dest_index[0] = pushed;

	return size - i;
}

int inflate_write_lzss(void* src, void* dest, int size, int lzss_offset, int lzss_length){
	int block_size = (lzss_offset + lzss_length + 7) >> 3;//Calculate how many bytes each logic block occupies

	int src_index = 0;
	int dest_index = 0;

	while(_write_lzss_block(src, dest, size, lzss_offset, lzss_length, block_size, &src_index, &dest_index)){}

	return dest_index;
}

int inflate_write_lzss_step(void* src, void* dest, int size, int lzss_offset, int lzss_length, int* src_index, int* dest_index){
	int block_size = (lzss_offset + lzss_length + 7) >> 3;//Calculate how many bytes each logic block occupies
	return _write_lzss_block(src, dest, size, lzss_offset, lzss_length, block_size, src_index, dest_index);
}

int inflate_test_compression_lzss(void* src, int size, int lzss_offset, int lzss_length){
	int block_size = (lzss_offset + lzss_length + 7) >> 3;//Calculate how many bytes each logic block occupies

	int write_size = 1 + (8 * block_size);

	uint8_t fake_dest[write_size];
	int fake_dest_index = 0;

	int src_index = 0;
	int result = 0;

	while(src_index != size){
		fake_dest_index = 0;
		_write_lzss_block(src, fake_dest, size, lzss_offset, lzss_length, block_size, &src_index, &fake_dest_index);
		result += fake_dest_index;
	}

	return result;
}

//--------------------------------------------------------------------------------------------------------------

static int _read_lzss_block(uint8_t* src, void* dest, int size, int lzss_offset, int lzss_length, int block_size, int* src_index, int* dest_index){
	int i = src_index[0];
	int pushed = dest_index[0];

	uint8_t head = src[i++];

	for(int blocks = 0; blocks < 8 && i < size; blocks++){
		int bit = (head >> blocks) & 1;
		inflate_lzss_unit unit = { 0 };

		if(!bit){//This bit is 0, therefore it is a symbol
			unit.data = src[i++];
			unit.is_symbol = 1;
		}
		else{//This bit is 1, therefore it is a lzss unit
			unit.offset = inflate_read_bits(&src[i], lzss_offset, 0) + 1;
			unit.size = inflate_read_bits(&src[i], lzss_length, lzss_offset) + block_size + 1;
			i += block_size;
		}

		pushed += inflate_lzss_decompress(dest, pushed, &unit);
	}

	src_index[0] = i;
	dest_index[0] = pushed;

	return size - i;
}

int inflate_read_lzss(void* src, void* dest, int size, int lzss_offset, int lzss_length){
	int block_size = (lzss_offset + lzss_length + 7) >> 3;//Calculate how many bytes each logic block occupies

	int src_index = 0;
	int dest_index = 0;

	while(_read_lzss_block(src, dest, size, lzss_offset, lzss_length, block_size, &src_index, &dest_index)){}
	return dest_index;
}

int inflate_read_lzss_step(void* src, void* dest, int size, int lzss_offset, int lzss_length, int* src_index, int* dest_index){
	int block_size = (lzss_offset + lzss_length + 7) >> 3;//Calculate how many bytes each logic block occupies
	return _read_lzss_block(src, dest, size, lzss_offset, lzss_length, block_size, src_index, dest_index);
}

//--------------------------------------------------------------------------------------------------------------

int inflate_lzss_compress(char* ptr, int size, int index, inflate_lzss_unit* unit, int offset_bits, int length_bits, int length_minimum){
	if(index >= size){ return 0; }

	const int dictionary_size = 1 << offset_bits;
	const int buffer_size = (1 << length_bits) + length_minimum;

	uint8_t* data = (uint8_t*)ptr;
	uint8_t symbol = data[index];

	int best_found = -1, best_found_size = length_minimum;
	int dictionary_top = index < dictionary_size ? 0 : (index - dictionary_size);
	int buffer_bottom = (size - index) > buffer_size ? (index + buffer_size) : size;

	int l = dictionary_top;
	for(; l < index; l++){
		if(data[l] != symbol){ continue; }

		int current_found = index - l; int current_size = 0;
		for(int k = index; k < buffer_bottom; k++, current_size++){
			if(data[k] != data[k - current_found]){ break; }
		}

		if(current_size > best_found_size){
			best_found = current_found;
			best_found_size = current_size;
		}
	}

	if(best_found == -1){
		unit[0] = (inflate_lzss_unit){ data[l], 1, 0, 0 };
		return 1;
	}

	unit[0] = (inflate_lzss_unit){ 0, 0, best_found, best_found_size };
	return best_found_size;
}

int inflate_lzss_decompress(char* ptr, int index, inflate_lzss_unit* unit){
	if(unit->is_symbol){
		ptr[index] = unit->data;
		return 1;
	}

	int offset = unit->offset;
	int length = unit->size;

	int offset_index = index - offset;
	uint8_t* data = (uint8_t*)ptr;
	for(int i = 0; i < length; i++, offset_index++, index++){
		data[index] = data[offset_index];
	}

	return length;
}

int inflate_compare_equals_lzss(inflate_lzss_unit* a, inflate_lzss_unit* b){
	int result = 1;
	result = result && (a->data == b->data);
	result = result && (a->offset == b->offset);
	result = result && (a->size == b->size);
	return result;
}
