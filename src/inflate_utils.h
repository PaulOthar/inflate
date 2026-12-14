#ifndef INFLATE_UTILS
#define INFLATE_UTILS

int inflate_write_bits(void* buffer, int data_size, int offset, int data);

int inflate_read_bits(void* buffer, int data_size, int offset);

#endif
