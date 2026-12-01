#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <stdlib.h>

typedef struct {
	int16_t id;
	int16_t count;
} Item;

#define MAX 999
static Item items[MAX+1];

static int cmp(const void *a, const void *b)
{
	const Item *x = a;
	const Item *y = b;
	// sort 0s to the end
	if (x->count == 0)
		return 1;
	if (y->count == 0)
		return -1;
	return x->count - y->count;
}

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");
	uint64_t input_size = st.st_size;

	char *input = mmap(0, input_size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (input == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	int x = 0;
	for (uint64_t i = 0; i < input_size; ++i) {
		char c = input[i];
		if ('0' <= c && c <= '9') {
			x = x*10 + c-'0';
		} else {
			items[x].id = x;
			items[x].count++;
			x = 0;
		}
	}

	qsort(items, ARRAYCOUNT(items), sizeof(Item), cmp);

	uint32_t res = items[0].id * items[1].id * items[2].id;
	printf("%u\n", res);

	if (munmap(input, input_size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
