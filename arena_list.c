/*
 * arena_list.c  —  Implementasi Linked List Berbasis Offset
 *
 * Penugasan Akhir Struktur Data 2026
 * Minggu 2: Struktur Data Dasar
 */

#include "arena_list.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* =========================================================
 *  HELPER INTERNAL
 * ========================================================= */

/*
 * Alokasikan satu node baru di dalam arena.
 * Layout: [ ArenaListNode | data_size bytes ]
 */
static arena_offset_t alloc_node(Arena *arena, size_t elem_size,
                                  const void *data)
{
    size_t total = sizeof(ArenaListNode) + elem_size;
    arena_offset_t node_off = arena_alloc(arena, total);
    if (node_off == ARENA_INVALID) {
        fprintf(stderr, "[list] ERROR: Gagal alokasi node (arena penuh).\n");
        return ARENA_INVALID;
    }

    ArenaListNode *node = (ArenaListNode *)arena_get(arena, node_off);
    node->next      = ARENA_INVALID;   /* belum ada next */
    node->data_size = elem_size;

    /* Salin data tepat setelah header node */
    uint8_t *data_ptr = (uint8_t *)(node + 1);
    memcpy(data_ptr, data, elem_size);

    return node_off;
}

/* Ambil pointer ke data dari sebuah node offset. */
static void *node_data(const Arena *arena, arena_offset_t node_off)
{
    ArenaListNode *node = (ArenaListNode *)arena_get(arena, node_off);
    if (!node) return NULL;
    return (void *)(node + 1);   /* data langsung setelah header */
}

/* =========================================================
 *  IMPLEMENTASI API
 * ========================================================= */

void arena_list_init(ArenaList *list, size_t elem_size)
{
    assert(list && elem_size > 0);
    list->head_offset = ARENA_INVALID;
    list->tail_offset = ARENA_INVALID;
    list->length      = 0;
    list->elem_size   = elem_size;
    printf("[list] Linked list diinisialisasi (elem_size=%zu byte).\n",
           elem_size);
}

arena_offset_t arena_list_push_back(Arena *arena, ArenaList *list,
                                     const void *data)
{
    assert(arena && list && data);

    arena_offset_t new_off = alloc_node(arena, list->elem_size, data);
    if (new_off == ARENA_INVALID) return ARENA_INVALID;

    if (list->head_offset == ARENA_INVALID) {
        /* List kosong — node pertama sekaligus terakhir */
        list->head_offset = new_off;
        list->tail_offset = new_off;
    } else {
        /* Sambungkan tail lama ke node baru via offset */
        ArenaListNode *tail = (ArenaListNode *)arena_get(arena, list->tail_offset);
        tail->next        = new_off;
        list->tail_offset = new_off;
    }

    list->length++;
    printf("[list] push_back  -> node@offset=%td (next=INVALID, length=%zu)\n",
           new_off, list->length);
    return new_off;
}

arena_offset_t arena_list_push_front(Arena *arena, ArenaList *list,
                                      const void *data)
{
    assert(arena && list && data);

    arena_offset_t new_off = alloc_node(arena, list->elem_size, data);
    if (new_off == ARENA_INVALID) return ARENA_INVALID;

    ArenaListNode *new_node = (ArenaListNode *)arena_get(arena, new_off);
    new_node->next = list->head_offset;   /* sambung ke head lama */

    list->head_offset = new_off;
    if (list->tail_offset == ARENA_INVALID)
        list->tail_offset = new_off;

    list->length++;
    printf("[list] push_front -> node@offset=%td (next=%td, length=%zu)\n",
           new_off,
           new_node->next,
           list->length);
    return new_off;
}

void *arena_list_get(const Arena *arena, const ArenaList *list, size_t index)
{
    assert(arena && list);

    if (index >= list->length) {
        fprintf(stderr, "[list] ERROR: Indeks %zu out-of-range (length=%zu).\n",
                index, list->length);
        return NULL;
    }

    arena_offset_t cur = list->head_offset;
    for (size_t i = 0; i < index; i++) {
        ArenaListNode *node = (ArenaListNode *)arena_get(arena, cur);
        cur = node->next;
    }
    return node_data(arena, cur);
}

void arena_list_traverse(const Arena *arena, const ArenaList *list,
                          void (*callback)(size_t, arena_offset_t, const void *))
{
    assert(arena && list && callback);

    arena_offset_t cur = list->head_offset;
    size_t idx = 0;

    while (cur != ARENA_INVALID) {
        ArenaListNode *node = (ArenaListNode *)arena_get(arena, cur);
        void *data = (void *)(node + 1);
        callback(idx, cur, data);
        cur = node->next;
        idx++;
    }
}

void arena_list_print(const Arena *arena, const ArenaList *list,
                       void (*print_data)(const void *), const char *label)
{
    printf(COLOR_CYAN "\n╭─────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "  LINKED LIST: " COLOR_RESET "%-47s" COLOR_CYAN "│\n" COLOR_RESET, label ? label : "");
    printf(COLOR_CYAN "├─────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Head offset: " COLOR_MAGENTA "%-6td" COLOR_RESET COLOR_CYAN "  Tail offset: " COLOR_MAGENTA "%-6td" COLOR_RESET COLOR_CYAN "  Length: " COLOR_GREEN "%-4zu" COLOR_RESET COLOR_CYAN "    │\n" COLOR_RESET,
           list->head_offset, list->tail_offset, list->length);
    printf(COLOR_CYAN "│" COLOR_RESET "  Elem size  : " COLOR_YELLOW "%-4zu" COLOR_RESET " byte(s)                                  " COLOR_CYAN "│\n" COLOR_RESET,
           list->elem_size);
    printf(COLOR_CYAN "├────────┬──────────────┬──────────────┬───────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD " Index  " COLOR_CYAN "│" COLOR_BOLD " Node Offset  " COLOR_CYAN "│" COLOR_BOLD " Next Offset  " COLOR_CYAN "│" COLOR_BOLD "  Data                 " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────┼──────────────┼──────────────┼───────────────────────┤\n" COLOR_RESET);

    if (list->head_offset == ARENA_INVALID) {
        printf(COLOR_CYAN "│" COLOR_RED "                    (list kosong)                            " COLOR_CYAN "│\n" COLOR_RESET);
        printf(COLOR_CYAN "╰────────┴──────────────┴──────────────┴───────────────────────╯\n" COLOR_RESET);
        return;
    }

    arena_offset_t cur = list->head_offset;
    size_t idx = 0;

    while (cur != ARENA_INVALID) {
        ArenaListNode *node = (ArenaListNode *)arena_get(arena, cur);
        void *data = (void *)(node + 1);

        printf(COLOR_CYAN "│  " COLOR_YELLOW "[%3zu]" COLOR_CYAN " │  " COLOR_MAGENTA "0x%04tX" COLOR_CYAN "      │  " COLOR_RESET, idx, cur);

        if (node->next == ARENA_INVALID)
            printf(COLOR_RED "  (NULL)       " COLOR_CYAN "│  " COLOR_RESET);
        else
            printf(COLOR_MAGENTA "  0x%04tX      " COLOR_CYAN "│  " COLOR_RESET, node->next);

        if (print_data) {
            print_data(data);
        } else {
            uint8_t *b = (uint8_t *)data;
            for (size_t j = 0; j < node->data_size && j < 6; j++)
                printf("%02X ", b[j]);
        }
        printf("\n");

        /* Cetak panah traversal (kecuali node terakhir) */
        if (node->next != ARENA_INVALID) {
            printf(COLOR_CYAN "│        │              │       ↓      │                       │\n" COLOR_RESET);
        }

        cur = node->next;
        idx++;
    }

    printf(COLOR_CYAN "╰────────┴──────────────┴──────────────┴───────────────────────╯\n" COLOR_RESET);

    /* Visualisasi rantai offset */
    printf("\n  Traversal: ");
    cur = list->head_offset;
    int first = 1;
    while (cur != ARENA_INVALID) {
        ArenaListNode *node = (ArenaListNode *)arena_get(arena, cur);
        if (!first) printf(" --> ");
        printf("[off=%td]", cur);
        first = 0;
        cur = node->next;
    }
    printf(" --> NULL\n");
}
