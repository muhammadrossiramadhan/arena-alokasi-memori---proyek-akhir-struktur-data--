/*
 * arena_array.c  —  Implementasi Array Kontigu Berbasis Arena
 *
 * Penugasan Akhir Struktur Data 2026
 * Minggu 2: Struktur Data Dasar
 */

#include "arena_array.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>

/* =========================================================
 *  HELPER INTERNAL
 * ========================================================= */

/* Ambil pointer ke header dari arena. */
static ArenaArrayHeader *get_header(const Arena *arena, const ArenaArray *arr)
{
    if (arr->header_offset == ARENA_INVALID) return NULL;
    return (ArenaArrayHeader *)arena_get(arena, arr->header_offset);
}

/* =========================================================
 *  IMPLEMENTASI API
 * ========================================================= */

ArenaArray arena_array_create(Arena *arena, size_t capacity, size_t elem_size)
{
    ArenaArray result;
    result.header_offset = ARENA_INVALID;

    if (!arena || capacity == 0 || elem_size == 0) {
        fprintf(stderr, "[array] ERROR: Parameter tidak valid.\n");
        return result;
    }

    /* 1. Alokasikan header metadata */
    arena_offset_t hdr_off = arena_alloc(arena, sizeof(ArenaArrayHeader));
    if (hdr_off == ARENA_INVALID) {
        fprintf(stderr, "[array] ERROR: Gagal alokasi header.\n");
        return result;
    }

    /* 2. Alokasikan blok data elemen secara kontigu */
    arena_offset_t data_off = arena_alloc(arena, capacity * elem_size);
    if (data_off == ARENA_INVALID) {
        fprintf(stderr, "[array] ERROR: Gagal alokasi blok data.\n");
        return result;
    }

    /* 3. Isi header */
    ArenaArrayHeader *hdr = (ArenaArrayHeader *)arena_get(arena, hdr_off);
    hdr->capacity    = capacity;
    hdr->length      = 0;
    hdr->elem_size   = elem_size;
    hdr->data_offset = data_off;

    result.header_offset = hdr_off;

    printf("[array] Array dibuat: capacity=%zu, elem_size=%zu byte, "
           "header@offset=%td, data@offset=%td\n",
           capacity, elem_size, hdr_off, data_off);

    return result;
}

int arena_array_push(Arena *arena, ArenaArray *arr, const void *elem)
{
    assert(arena && arr && elem);

    ArenaArrayHeader *hdr = get_header(arena, arr);
    if (!hdr) {
        fprintf(stderr, "[array] ERROR: Header tidak valid.\n");
        return -1;
    }
    if (hdr->length >= hdr->capacity) {
        fprintf(stderr, "[array] ERROR: Array penuh (%zu/%zu).\n",
                hdr->length, hdr->capacity);
        return -1;
    }

    /* Hitung offset byte ke slot berikutnya */
    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    uint8_t *slot      = data_base + (hdr->length * hdr->elem_size);
    memcpy(slot, elem, hdr->elem_size);
    hdr->length++;

    return 0;
}

void *arena_array_get(const Arena *arena, const ArenaArray *arr, size_t index)
{
    assert(arena && arr);

    ArenaArrayHeader *hdr = get_header(arena, arr);
    if (!hdr) return NULL;
    if (index >= hdr->length) {
        fprintf(stderr, "[array] ERROR: Indeks %zu out-of-range (length=%zu).\n",
                index, hdr->length);
        return NULL;
    }

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    return (void *)(data_base + index * hdr->elem_size);
}

int arena_array_set(Arena *arena, ArenaArray *arr, size_t index, const void *elem)
{
    assert(arena && arr && elem);

    ArenaArrayHeader *hdr = get_header(arena, arr);
    if (!hdr) return -1;
    if (index >= hdr->length) {
        fprintf(stderr, "[array] ERROR: Indeks %zu out-of-range.\n", index);
        return -1;
    }

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);
    memcpy(data_base + index * hdr->elem_size, elem, hdr->elem_size);
    return 0;
}

size_t arena_array_length(const Arena *arena, const ArenaArray *arr)
{
    ArenaArrayHeader *hdr = get_header(arena, arr);
    return hdr ? hdr->length : 0;
}

arena_offset_t arena_array_data_offset(const Arena *arena, const ArenaArray *arr)
{
    ArenaArrayHeader *hdr = get_header(arena, arr);
    return hdr ? hdr->data_offset : ARENA_INVALID;
}

void arena_array_print(const Arena *arena, const ArenaArray *arr,
                       void (*print_elem)(const void *), const char *label)
{
    ArenaArrayHeader *hdr = get_header(arena, arr);
    if (!hdr) {
        printf("[array] Handle tidak valid.\n");
        return;
    }

    printf(COLOR_CYAN "\n╭─────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "  ARRAY: " COLOR_RESET "%-43s" COLOR_CYAN "│\n" COLOR_RESET, label ? label : "");
    printf(COLOR_CYAN "├─────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Header offset : " COLOR_MAGENTA "%-5td" COLOR_RESET COLOR_CYAN "  │  " COLOR_RESET "Data offset : " COLOR_MAGENTA "%-5td" COLOR_RESET COLOR_CYAN "      │\n" COLOR_RESET,
           arr->header_offset, hdr->data_offset);
    printf(COLOR_CYAN "│" COLOR_RESET "  Kapasitas     : " COLOR_YELLOW "%-5zu" COLOR_RESET COLOR_CYAN "  │  " COLOR_RESET "Terisi      : " COLOR_GREEN "%-5zu" COLOR_RESET COLOR_CYAN "      │\n" COLOR_RESET,
           hdr->capacity, hdr->length);
    printf(COLOR_CYAN "│" COLOR_RESET "  Elem size     : " COLOR_YELLOW "%-5zu" COLOR_RESET " byte(s)                      " COLOR_CYAN "│\n" COLOR_RESET,
           hdr->elem_size);
    printf(COLOR_CYAN "├────────┬────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD " Index  " COLOR_CYAN "│" COLOR_BOLD "  Offset (arena)  " COLOR_CYAN "│" COLOR_BOLD "  Isi Data               " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────┼──────────────────┼─────────────────────────┤\n" COLOR_RESET);

    uint8_t *data_base = (uint8_t *)arena_get(arena, hdr->data_offset);

    for (size_t i = 0; i < hdr->length; i++) {
        void *elem     = data_base + i * hdr->elem_size;
        ptrdiff_t off  = hdr->data_offset + (ptrdiff_t)(i * hdr->elem_size);

        printf(COLOR_CYAN "│  " COLOR_YELLOW "[%3zu]" COLOR_CYAN " │  " COLOR_MAGENTA "0x%04tX" COLOR_CYAN "          │  " COLOR_RESET, i, off);
        if (print_elem) {
            print_elem(elem);
        } else {
            /* Default: cetak raw hex */
            uint8_t *b = (uint8_t *)elem;
            for (size_t j = 0; j < hdr->elem_size && j < 8; j++)
                printf("%02X ", b[j]);
        }
        printf(COLOR_CYAN " \n" COLOR_RESET);
    }

    printf(COLOR_CYAN "╰────────┴──────────────────┴─────────────────────────╯\n" COLOR_RESET);
}
