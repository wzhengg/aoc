#define AOC_IMPLEMENTATION
#include "aoc.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct {
	int32_t x;
	int32_t y;
} Vec2;

static Vec2 vec2_add(Vec2 a, Vec2 b)
{
	Vec2 v = {
		.x = a.x + b.x,
		.y = a.y + b.y
	};
	return v;
}

typedef enum { AT, BETWEEN, FROM } Type;

typedef struct {
	Type type;
	String id;
	Vec2 coord;

	// between
	String a, b;

	// from
	Vec2 offset;
	String from;
} Node;

typedef struct Map Map;
struct Map {
	Map *child[4];
	String id;
	Node *node;
};

// https://nullprogram.com/blog/2023/09/30/
static Node **map_get(Map **m, String id, Arena *arena)
{
	uint64_t h = 0x100;
    for (size_t i = 0; i < id.size; i++) {
        h ^= id.data[i];
        h *= 1111111111111111111u;
    }
    for (; *m; h <<= 2) {
		if (str_eq((*m)->id, id))
			return &(*m)->node;
		m = &(*m)->child[h>>62];
	}
	if (!arena) return 0;
	*m = arena_alloc(arena, Map, 1);
	(*m)->id = id;
	return &(*m)->node;
}

// assume dependency graph has a valid ordering
static Vec2 find(String id, Map **map)
{
	Node **p = map_get(map, id, 0);
	if (!p) fatalf("invalid input");
	Node *node = *p;
	switch (node->type) {
	case AT: break;
	case FROM: {
		Vec2 coord = find(node->from, map);
		node->coord = vec2_add(coord, node->offset);
		break;
	}
	case BETWEEN: {
		Vec2 coord1 = find(node->a, map);
		Vec2 coord2 = find(node->b, map);
		Vec2 coord = vec2_add(coord1, coord2);
		coord.x /= 2; coord.y /= 2;
		node->coord = coord;
		break;
	}
	}
	node->type = AT;
	return node->coord;
}

static int32_t str_parse_int(String s)
{
	int32_t x = 0, sign = 1;
	size_t i = 0;
	if (s.size >= 1 && (s.data[i] == '-' || s.data[i] == '+'))
		sign = s.data[i++] == '+' ? 1 : -1;
	for (; i < s.size; ++i) {
		char c = s.data[i];
		if (c < '0' || c > '9') break;
		x = x*10 + c-'0';
	}
	return sign * x;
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

	static uint8_t mem[150*1024];
	Arena arena;
	arena_init(&arena, mem, sizeof(mem));

	String input = str(buf, size);
	Strings lines = str_split(input, STR("\n"), &arena);
	Map *map = 0;

	for (uint64_t i = 0; i < lines.len; ++i) {
		String line = lines.arr[i];

		StrPair p;
		Node *node = arena_alloc(&arena, Node, 1);

		if (str_contains(line, STR("at"))) {
			node->type = AT;
			p = str_cut_sep(line, STR(" is at "));
			node->id = p.head;
			p = str_cut_sep(p.tail, STR(","));
			node->coord.x = str_parse_int(p.head);
			node->coord.y = str_parse_int(p.tail);
		} else if (str_contains(line, STR("from"))) {
			node->type = FROM;
			p = str_cut_sep(line, STR(" is "));
			node->id = p.head;
			p = str_cut_sep(p.tail, STR(" from "));
			node->from = p.tail;
			p = str_cut_sep(p.head, STR(","));
			node->offset.x = str_parse_int(p.head);
			node->offset.y = str_parse_int(p.tail);
		} else {
			node->type = BETWEEN;
			p = str_cut_sep(line, STR(" is between "));
			node->id = p.head;
			p = str_cut_sep(p.tail, STR(" and "));
			node->a = p.head;
			node->b = p.tail;
		}

		*map_get(&map, node->id, &arena) = node;
	}

	Vec2 res = find(STR("SHOVEL"), &map);
	printf("%u,%u\n", res.x, res.y);

	if (munmap(buf, size) < 0)
		fatalf("munmap failed\n");

	return 0;
}
