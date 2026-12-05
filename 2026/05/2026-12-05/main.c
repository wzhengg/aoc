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
	uint64_t cap;
	uint64_t len;
} Strings;

static String *push(Strings *strs, Arena *arena)
{
	if (strs->len >= strs->cap) {
		uint64_t new_cap = strs->cap ? 2*strs->cap : 1;
		strs->arr = arena_resize_align(arena, strs->arr, strs->cap*sizeof(String), new_cap*sizeof(String), __alignof(String));
		strs->cap = new_cap;
	}
	return strs->arr + strs->len++;
}

typedef struct Set Set;
struct Set {
	Set *child[4];
	int  key;
};

static uint32_t hash32(uint32_t x)
{
	x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
	return x;
}

static int set_contains(Set **m, int key, Arena *arena)
{
	for (uint32_t h = hash32(key); *m; h <<= 2) {
		if ((*m)->key == key)
			return 1;
		m = &(*m)->child[h>>30];
	}
	if (!arena)
		return 0;
	*m = arena_alloc(arena, Set, 1);
	(*m)->key = key;
	return 0;
}

static int oct(int x)
{
	int p = 0;
	while (pow(8, p) < x)
		p++;
	int r = 0;
	while (p >= 0) {
		int n = x / (int)pow(8, p);
		r = r*10 + n;
		x -= n * (int)pow(8, p);
		p--;
	}
	return r;
}

static int replace_digits(int x, int from, int to)
{
	int tmp = x;
	int p = 0;
	do {
		if (tmp%10 == from) {
			int m = x % (int)powf(10, p);
			x /= powf(10, p+1);
			x = x*powf(10, p+1) + to*powf(10, p);
			x += m;
		}
		tmp/=10, ++p;
	} while (tmp);
	return x;
}

static int op(String btn, int val)
{
	String s = unbracket(btn);
	switch (s.data[0]) {
	case 'b': {
		val /= 10;
		break;
	}
	case 'o': {
		val = oct(val);
		break;
	}
	case '*': {
		String num = str(s.data+1, s.size-1);
		val *= parseint(num);
		break;
	}
	case '/': {
		String num = str(s.data+1, s.size-1);
		val /= parseint(num);
		break;
	}
	default: {
		Pair p = cutsep(s, STR("->"));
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

static void backtrack(Strings btns, int n, int val, Set **set, int *sum, Arena *arena)
{
	if (n <= 0) {
		if (!set_contains(set, val, arena))
			*sum += val;
		return;
	}
	for (uint64_t i = 0; i < btns.len; ++i) {
		int nextval = op(btns.arr[i], val);
		backtrack(btns, n-1, nextval, set, sum, arena);
	}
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

	static uint8_t mem[10*1024];
	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	Strings strs = {0};
	String input = {buf, size};
	Pair pair = {.tail = input};
	while (pair.tail.size) {
		pair = cutset(pair.tail, STR(" \n"));
		*push(&strs, &arena) = pair.head;
	}

	Set *set = 0;
	int res = 0;
	backtrack(strs, 3, 0, &set, &res, &arena);
	printf("%d\n", res);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
