/*
 * arena_stack.c  —  Implementasi Stack Berbasis Arena
 * Penugasan Akhir Struktur Data 2026
 */

#include "arena_stack.h"
#include <stdio.h>
#include <string.h>

static ArenaStackHeader *get_header(const Arena *arena, const ArenaStack *stack) {
    if (stack->header_offset == ARENA_INVALID) return NULL;
    return (ArenaStackHeader *)arena_get(arena, stack->header_offset);
}

ArenaStack arena_stack_create(Arena *arena, size_t capacity, size_t elem_size) {
    ArenaStack result;
    result.header_offset = ARENA_INVALID;

    arena_offset_t hdr_off = arena_alloc(arena, sizeof(ArenaStackHeader));
    if (hdr_off == ARENA_INVALID) return result;

    arena_offset_t data_off = arena_alloc(arena, capacity * elem_size);
    if (data_off == ARENA_INVALID) return result;

    ArenaStackHeader *hdr = (ArenaStackHeader *)arena_get(arena, hdr_off);
    hdr->capacity    = capacity;
    hdr->top         = 0;
    hdr->elem_size   = elem_size;
    hdr->data_offset = data_off;

    result.header_offset = hdr_off;
    return result;
}

int arena_stack_push(Arena *arena, ArenaStack *stack, const void *elem) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    if (!hdr || hdr->top >= hdr->capacity) return -1;

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    uint8_t *slot      = data_base + (hdr->top * hdr->elem_size);
    memcpy(slot, elem, hdr->elem_size);
    hdr->top++;
    return 0;
}

int arena_stack_pop(Arena *arena, ArenaStack *stack, void *out_elem) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    if (!hdr || hdr->top == 0) return -1;

    hdr->top--;
    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    uint8_t *slot      = data_base + (hdr->top * hdr->elem_size);
    memcpy(out_elem, slot, hdr->elem_size);
    return 0;
}

bool arena_stack_is_empty(const Arena *arena, const ArenaStack *stack) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    return (hdr == NULL || hdr->top == 0);
}

void *arena_stack_get(const Arena *arena, const ArenaStack *stack, size_t index) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    if (!hdr || index >= hdr->top) return NULL;

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    return (void *)(data_base + (index * hdr->elem_size));
}

size_t arena_stack_get_top(const Arena *arena, const ArenaStack *stack) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    return hdr ? hdr->top : 0;
}

void arena_stack_print(const Arena *arena, const ArenaStack *stack, 
                       void (*print_elem)(const void *), const char *label) {
    ArenaStackHeader *hdr = get_header(arena, stack);
    if (!hdr) return;

    printf("\n--- Isi Stack: %s (%zu/%zu) ---\n", label, hdr->top, hdr->capacity);
    if (hdr->top == 0) {
        printf("    (Stack kosong)\n");
        return;
    }

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    for (size_t i = hdr->top; i > 0; i--) {
        size_t idx = i - 1;
        void *elem = data_base + (idx * hdr->elem_size);
        
        if (idx == hdr->top - 1) printf("  -> [TOP] ");
        else printf("           ");
        
        if (print_elem) print_elem(elem);
        printf("\n");
    }
}