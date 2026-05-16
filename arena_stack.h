#ifndef ARENA_STACK_H
#define ARENA_STACK_H

/*
 * arena_stack.h  —  Stack (Tumpukan) Berbasis Arena
 * Penugasan Akhir Struktur Data 2026
 */

#include "arena.h"
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    size_t         capacity;
    size_t         top;
    size_t         elem_size;
    arena_offset_t data_offset;
} ArenaStackHeader;

typedef struct {
    arena_offset_t header_offset;
} ArenaStack;

ArenaStack arena_stack_create(Arena *arena, size_t capacity, size_t elem_size);
int arena_stack_push(Arena *arena, ArenaStack *stack, const void *elem);
int arena_stack_pop(Arena *arena, ArenaStack *stack, void *out_elem);
bool arena_stack_is_empty(const Arena *arena, const ArenaStack *stack);
void *arena_stack_get(const Arena *arena, const ArenaStack *stack, size_t index);
size_t arena_stack_get_top(const Arena *arena, const ArenaStack *stack);
void arena_stack_print(const Arena *arena, const ArenaStack *stack, 
                       void (*print_elem)(const void *), const char *label);

#endif /* ARENA_STACK_H */