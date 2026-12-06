#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <math.h>

typedef struct {
	char  *data;
	size_t size;
} String;

#define STR(s) str(s, sizeof(s)-1)
static String str(char *data, size_t size)
{
	return (String){.data = data, .size = size};
}

static int eq(String a, String b)
{
	return a.size == b.size && !memcmp(a.data, b.data, a.size);
}

typedef struct {
	String head;
	String tail;
} Pair;

static Pair cutset(String s, String set)
{
	size_t i;
	int found = 0;
	for (i = 0; i < s.size; ++i) {
		for (size_t j = 0; j < set.size; ++j) {
			if (s.data[i] == set.data[j]) {
				found = 1;
				break;
			}
		}
		if (found) break;
	}
	Pair p = {.head = str(s.data, i)};
	if (i < s.size-1)
		p.tail = str(s.data+i+1, s.size-i-1);
	return p;
}

static Pair cutsep(String s, String sep)
{
	size_t i;
	int found = 0;
	for (i = 0; i+sep.size <= s.size; ++i) {
		if (eq(str(s.data+i, sep.size), sep)) {
			found = 1;
			break;
		}
	}
	Pair p = {0};
	if (found) {
		if (i > 0)
			p.head = str(s.data, i);
		if (i+sep.size < s.size)
			p.tail = str(s.data+i+sep.size, s.size-i-sep.size);
	} else {
		p.head = s;
	}
	return p;
}

static String unbracket(String s)
{
	if (s.size < 2 || s.data[0] != '[' || s.data[s.size-1] != ']')
		fatalf("expected square brackets\n");
	return str(s.data+1, s.size-2);
}

static int parseint(String s)
{
	int x = 0;
	for (size_t i = 0; i < s.size; ++i) {
		char c = s.data[i];
		if (c < '0' || c > '9') break;
		x = x*10 + c-'0';
	}
	return x;
}

typedef struct {
	String  *arr;
	uint32_t cap;
	uint32_t len;
} Strings;

static String *push(Strings *strs, Arena *arena)
{
	if (strs->len >= strs->cap) {
		uint32_t new_cap = strs->cap ? 2*strs->cap : 1;
		strs->arr = arena_resize_align(arena, strs->arr, strs->cap*sizeof(String), new_cap*sizeof(String), __alignof(String));
		strs->cap = new_cap;
	}
	return strs->arr + strs->len++;
}

static uint32_t dec_to_oct(uint32_t x)
{
	int p = 0;
	while (pow(8, p) < x)
		p++;
	uint32_t r = 0;
	while (p >= 0) {
		int n = x / (int)pow(8, p);
		r = r*10 + n;
		x -= n * (int)pow(8, p);
		p--;
	}
	return r;
}

static uint32_t replace_digits(uint32_t x, uint32_t from, uint32_t to)
{
	uint32_t tmp = x;
	int p = 0;
	do {
		if (tmp%10 == from) {
			uint32_t m = x % (int)powf(10, p);
			x /= powf(10, p+1);
			x = x*powf(10, p+1) + to*powf(10, p);
			x += m;
		}
		tmp/=10, ++p;
	} while (tmp);
	return x;
}

static uint32_t do_op(String op, uint32_t val)
{
	switch (op.data[0]) {
	case 'b': {
		val /= 10;
		break;
	}
	case 'o': {
		val = dec_to_oct(val);
		break;
	}
	case '*': {
		String num = str(op.data+1, op.size-1);
		val *= parseint(num);
		break;
	}
	case '/': {
		String num = str(op.data+1, op.size-1);
		val /= parseint(num);
		break;
	}
	default: {
		Pair p = cutsep(op, STR("->"));
		if (p.tail.size) {
			int a = parseint(p.head);
			int b = parseint(p.tail);
			val = replace_digits(val, a, b);
		} else {
			val = val*10 + parseint(p.head);
		}
		break;
	}
	}
	return val;
}

static uint32_t dfs(Strings ops, uint32_t val)
{
	static uint8_t set[10000] = {0};
	if (val >= ARRAYCOUNT(set) || set[val])
		return 0;
	set[val] = 1;
	uint32_t sum = val;
	for (uint32_t i = 0; i < ops.len; ++i) {
		uint32_t next = do_op(ops.arr[i], val);
		sum += dfs(ops, next);
	}
	return sum;
}

int main(void)
{
	int fd = open("input.txt", O_RDONLY);
	if (fd < 0)
		fatalf("open failed\n");

	struct stat st;
	if (fstat(fd, &st) < 0)
		fatalf("fstat failed\n");

	size_t size = st.st_size;
	char *buf = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0);
	if (buf == MAP_FAILED)
		fatalf("mmap failed\n");

	if (close(fd) < 0)
		fatalf("close failed\n");

	static uint8_t mem[1024];
	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	Strings ops = {0};
	String input = {buf, size};
	Pair pair = {.tail = input};
	while (pair.tail.size) {
		pair = cutset(pair.tail, STR(" \n"));
		*push(&ops, &arena) = unbracket(pair.head);
	}

	uint32_t sum = dfs(ops, 0);
	printf("%u\n", sum);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
