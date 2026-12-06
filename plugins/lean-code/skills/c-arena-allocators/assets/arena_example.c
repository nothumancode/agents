/* arena_example.c - exercises arena.h and shows the common patterns.

   Build and run:
       cc -std=c11 -Wall -Wextra -g arena_example.c -o arena_example && ./arena_example
   With sanitisers (reports use-after-reset):
       cc -std=c11 -Wall -Wextra -g -fsanitize=address,undefined arena_example.c -o arena_example && ./arena_example
*/
#include "arena.h"

typedef struct node node;
struct node {
    node *next;
    int   value;
};

typedef struct {
    str8  name;
    float x, y;
} entity;

/* Pattern: a function that returns data takes the arena for its result, and a separate
   arena for scratch work. The two must not be the same arena. */
static str8 join_names(arena *result_arena, arena *scratch, const entity *entities, size_t count) {
    arena_temp tmp = arena_temp_begin(scratch);

    size_t *lengths = push_array(scratch, size_t, count);       /* scratch: gone at temp_end */
    size_t total = 0;
    for (size_t i = 0; i < count; ++i) {
        lengths[i] = entities[i].name.count;
        total += lengths[i] + (i ? 2 : 0);
    }

    char *out = push_array_no_zero(result_arena, char, total + 1);
    size_t at = 0;
    for (size_t i = 0; i < count; ++i) {
        if (i) { out[at++] = ','; out[at++] = ' '; }
        memcpy(out + at, entities[i].name.data, lengths[i]);
        at += lengths[i];
    }
    out[at] = 0;

    arena_temp_end(tmp);
    return (str8){ out, at };
}

/* Pattern: a linked list whose nodes all share the arena's lifetime. No per-node free. */
static node *push_node(arena *a, node *head, int value) {
    node *n = push_struct(a, node);
    n->value = value;
    n->next = head;
    return n;
}

int main(void) {
    /* Permanent: lives for the whole run. OS-backed, grows by committing pages. */
    arena perm = arena_reserve(64ull * 1024 * 1024);
    /* Frame: cleared after every unit of work. */
    arena frame = arena_reserve(16ull * 1024 * 1024);
    /* Scratch: a fixed block carved from the permanent arena. */
    arena scratch = arena_sub(&perm, 1024 * 1024);

    entity *entities = push_array(&perm, entity, 3);
    entities[0].name = arena_str_copy(&perm, str8_lit("ada"));
    entities[1].name = arena_str_copy(&perm, str8_lit("grace"));
    entities[2].name = arena_sprintf(&perm, "unit-%d", 7);

    long long checksum = 0;
    for (int frame_index = 0; frame_index < 1000; ++frame_index) {
        /* Everything pushed into `frame` here is released by one call below. */
        str8 joined = join_names(&frame, &scratch, entities, 3);
        node *list = 0;
        for (int i = 0; i < 100; ++i) list = push_node(&frame, list, i * frame_index);
        for (node *n = list; n; n = n->next) checksum += n->value;
        checksum += (long long)joined.count;

        arena_check(&scratch);                                    /* no temp scope left open */
        arena_clear(&frame);                                      /* end of the frame lifetime */
    }

    /* Pattern: upper bound known, exact count not. Push the bound, then give back the rest. */
    int *evens = push_array_no_zero(&perm, int, 1000);
    size_t even_count = 0;
    for (int i = 0; i < 1000; ++i) if ((i * 7) % 3 == 0) evens[even_count++] = i;
    arena_pop_to(&perm, (size_t)((uint8_t *)(evens + even_count) - perm.base));
    checksum += (long long)even_count;

    printf("entities: %.*s, %.*s, %.*s\n",
           (int)entities[0].name.count, entities[0].name.data,
           (int)entities[1].name.count, entities[1].name.data,
           (int)entities[2].name.count, entities[2].name.data);
    printf("checksum %lld, permanent used %zu bytes, committed %zu bytes\n", checksum, perm.used, perm.committed);

    arena_release(&frame);
    arena_release(&perm);                                         /* scratch lived inside perm */
    return checksum == 2472543334ll ? 0 : 1;
}
