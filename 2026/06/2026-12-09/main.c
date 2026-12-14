#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
	uint32_t *arr;
	uint64_t len;
	uint64_t cap;
} Numbers;

typedef struct Node Node;

typedef struct {
	Node *head;
	Node *tail;
	uint32_t len;
} List;

struct Node {
	uint32_t id;
	Numbers edges;
	int seen;
	Node *list_next;
	Node *hash_next;
};

typedef struct {
	Node **data;
	uint32_t cap;
} HashTable;

// https://nullprogram.com/blog/2018/07/31/
static uint32_t hash32(uint32_t x)
{
	x ^= x >> 17;
    x *= 0xed5ad4bbU;
    x ^= x >> 11;
    x *= 0xac4c1b51U;
    x ^= x >> 15;
    x *= 0x31848babU;
    return x ^ (x >> 14);
}

static HashTable ht_new(Arena *arena, uint32_t cap)
{
	HashTable ht = {0};
	ht.cap = cap;
	ht.data = arena_alloc(arena, Node *, ht.cap);
	return ht;
}

static Node *ht_get(HashTable *ht, uint32_t id, Arena *arena)
{
	uint32_t i = hash32(id) % ht->cap;
	for (Node *n = ht->data[i]; n; n = n->hash_next)
		if (n->id == id) return n;
	if (!arena)
		return 0;
	Node *n = arena_alloc(arena, Node, 1);
	n->id = id;
	n->hash_next = ht->data[i];
	ht->data[i] = n;
	return n;
}

static List get_corners(HashTable *ht)
{
	List corners = {0};
	for (uint32_t i = 0; i < ht->cap; ++i) {
		for (Node *n = ht->data[i]; n; n = n->hash_next) {
			if (n->edges.len == 2) {
				if (!corners.head) {
					corners.head = corners.tail = n;
				} else {
					corners.tail->list_next = n;
					corners.tail = n;
				}
				corners.len++;
			}
		}
	}
	return corners;
}

static uint32_t get_middle_id(HashTable *ht)
{
	List queue = get_corners(ht);
	for (Node *n = queue.head; n; n = n->list_next) {
		n->seen = 1;
	}

	while (queue.len != 1) {
		for (uint32_t len = queue.len; len; --len) {
			Node *node = queue.head;
			if (queue.head == queue.tail)
				queue.head = queue.tail = 0;
			else
				queue.head = queue.head->list_next;
			queue.len--;

			for (uint64_t i = 0; i < node->edges.len; ++i) {
				Node *edge = ht_get(ht, node->edges.arr[i], 0);
				if (!edge->seen) {
					if (queue.head) {
						queue.tail->list_next = edge;
						queue.tail = edge;
					} else {
						queue.head = queue.tail = edge;
					}
					queue.len++;
					edge->seen = 1;
				}
			}
		}
	}

	return queue.head->id;
}

static uint32_t str_parse_uint(String s)
{
	uint32_t x = 0;
	for (size_t i = 0; i < s.size; ++i) {
		char c = s.data[i];
		if (c < '0' || c > '9') break;
		x = x*10 + c-'0';
	}
	return x;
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

	static uint8_t mem[1024*1024*1024];
	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	HashTable g = ht_new(&arena, 4007);

	String input = str(buf, size);
	StrPair p = {.tail = input};
	while (p.tail.size) {
		p = str_cut_sep(p.tail, STR("\n"));

		String line = p.head;
		StrPair parts = str_cut_sep(line, STR("-"));

		String id = parts.head;
		Strings ids = str_split(parts.tail, STR(","), &arena);

		uint32_t v = str_parse_uint(id);
		Node *n = ht_get(&g, v, &arena);
		for (uint64_t i = 0; i < ids.len; ++i) {
			uint32_t x = str_parse_uint(ids.arr[i]);
			*da_push(&n->edges, &arena) = x;
			Node *m = ht_get(&g, x, &arena);
			*da_push(&m->edges, &arena) = v;
		}
	}

	uint32_t res = get_middle_id(&g);
	printf("%u\n", res);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
