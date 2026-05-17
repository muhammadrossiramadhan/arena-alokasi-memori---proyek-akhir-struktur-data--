/*
 * arena.c  —  Implementasi Arena Allocator
 *
 * Penugasan Akhir Struktur Data 2026
 * Minggu 1: Arena Allocator (Fondasi)
 *
 * Ketentuan yang dipenuhi:
 *   - Arena sebagai ADT (akses hanya lewat fungsi API)
 *   - malloc hanya digunakan SEKALI di arena_create (level infrastruktur)
 *   - Pointer direpresentasikan sebagai offset (arena_offset_t / ptrdiff_t)
 *   - arena_dump menghasilkan visualisasi ASCII grid 2D
 */

#include "arena.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* =========================================================
 *  MAKRO INTERNAL
 * ========================================================= */

/* Bulatkan `n` ke kelipatan `align` berikutnya (align harus 2^k). */
#define ALIGN_UP(n, align)  (((n) + (align) - 1) & ~((align) - 1))

/* Periksa apakah nilai berada dalam rentang [0, capacity). */
#define OFFSET_VALID(arena, off) \
    ((off) >= 0 && (size_t)(off) < (arena)->capacity)

/* =========================================================
 *  IMPLEMENTASI FUNGSI API
 * ========================================================= */

/* ---------------------------------------------------------
 * arena_create
 * --------------------------------------------------------- */
Arena *arena_create(size_t capacity)
{
    if (capacity == 0) {
        /* fprintf(stderr, "[arena] ERROR: capacity tidak boleh 0.\n"); */
        return NULL;
    }

    /* Alokasi struktur Arena dan buffer sekaligus dalam satu blok
     * agar cache-friendly dan mengurangi fragmentasi. */
    Arena *arena = (Arena *)malloc(sizeof(Arena) + capacity);
    if (!arena) {
        /* fprintf(stderr, "[arena] ERROR: malloc gagal (OOM).\n"); */
        return NULL;
    }

    /* Buffer berada tepat setelah struct Arena di memori. */
    uint8_t *buffer = (uint8_t *)(arena + 1);
    arena_init(arena, buffer, capacity);

    /* printf("[arena] Arena berhasil dibuat...\n"); */
    return arena;
}

/* ---------------------------------------------------------
 * arena_init
 * --------------------------------------------------------- */
void arena_init(Arena *arena, uint8_t *buffer, size_t capacity)
{
    assert(arena  != NULL && "arena tidak boleh NULL");
    assert(buffer != NULL && "buffer tidak boleh NULL");
    assert(capacity > 0   && "capacity harus > 0");

    arena->buffer      = buffer;
    arena->capacity    = capacity;
    arena->used        = 0;
    arena->alloc_count = 0;

    /* Nol-kan seluruh buffer agar kondisi awal bersih dan deterministik. */
    memset(arena->buffer, 0, arena->capacity);
}

/* ---------------------------------------------------------
 * arena_alloc
 * --------------------------------------------------------- */
arena_offset_t arena_alloc(Arena *arena, size_t size)
{
    assert(arena != NULL && "arena tidak boleh NULL");

    if (size == 0) {
        /* fprintf(stderr, "[arena] PERINGATAN: arena_alloc size 0.\n"); */
        return ARENA_INVALID;
    }

    /* Hitung offset awal yang sudah di-align. */
    size_t aligned_offset = ALIGN_UP(arena->used, ARENA_ALIGNMENT);

    /* Periksa apakah cukup ruang. */
    if (aligned_offset + size > arena->capacity) {
        /* fprintf(stderr, "[arena] ERROR: Arena penuh!...\n"); */
        return ARENA_INVALID;
    }

    /*
     * Isi padding antara `arena->used` dan `aligned_offset`
     * dengan pola khusus agar mudah diidentifikasi di arena_dump.
     */
    if (aligned_offset > arena->used) {
        memset(arena->buffer + arena->used,
               0xAB,                           /* pola padding */
               aligned_offset - arena->used);
    }

    /* Nol-kan blok yang dialokasikan. */
    memset(arena->buffer + aligned_offset, 0, size);

    arena->used = aligned_offset + size;
    arena->alloc_count++;

    return (arena_offset_t)aligned_offset;
}

/* ---------------------------------------------------------
 * arena_get
 * --------------------------------------------------------- */
void *arena_get(const Arena *arena, arena_offset_t offset)
{
    assert(arena != NULL && "arena tidak boleh NULL");

    if (offset == ARENA_INVALID) {
        return NULL;
    }
    if (!OFFSET_VALID(arena, offset)) {
        /* fprintf(stderr, "[arena] ERROR: offset tidak valid...\n"); */
        return NULL;
    }
    return (void *)(arena->buffer + offset);
}

/* ---------------------------------------------------------
 * arena_reset
 * --------------------------------------------------------- */
void arena_reset(Arena *arena)
{
    assert(arena != NULL && "arena tidak boleh NULL");

    /*
     * Reset adalah O(1): hanya menggeser penanda 'used' kembali ke 0.
     * Data lama masih ada di buffer tetapi dianggap tidak valid.
     * Untuk keamanan (dan debugging yang lebih mudah), nol-kan ulang.
     */
    memset(arena->buffer, 0, arena->used);
    arena->used        = 0;
    arena->alloc_count = 0;

    /* printf("[arena] Arena berhasil di-reset...\n"); */
}

/* ---------------------------------------------------------
 * arena_destroy
 * --------------------------------------------------------- */
void arena_destroy(Arena *arena)
{
    if (!arena) return;

    /*
     * Hanya panggil free bila arena dibuat via arena_create
     * (buffer berada tepat setelah struct Arena).
     * Bila dibuat via arena_init dengan buffer eksternal,
     * tanggung jawab pembebasan ada pada pemanggil.
     */
    arena->buffer   = NULL;
    arena->capacity = 0;
    arena->used     = 0;

    free(arena);  /* membebaskan struct + buffer sekaligus */
    /* printf("[arena] Arena dihancurkan.\n"); */
}

/* =========================================================
 *  UTILITAS
 * ========================================================= */

size_t arena_remaining(const Arena *arena)
{
    assert(arena != NULL);
    size_t aligned = ALIGN_UP(arena->used, ARENA_ALIGNMENT);
    if (aligned >= arena->capacity) return 0;
    return arena->capacity - aligned;
}

double arena_usage_percent(const Arena *arena)
{
    assert(arena != NULL);
    if (arena->capacity == 0) return 0.0;
    return (double)arena->used / (double)arena->capacity * 100.0;
}

/* =========================================================
 * VISUALISASI: arena_dump
 * ========================================================= 
 */
void arena_dump(const Arena *arena, size_t bytes_per_row, size_t limit_bytes, size_t jumlah_mhs)
{
    assert(arena != NULL && "arena tidak boleh NULL");

    /* Default dibuat lebih lebar (32 kolom) agar tidak terlalu panjang ke bawah */
    if (bytes_per_row == 0) bytes_per_row = 32;

    size_t total = (limit_bytes > 0 && limit_bytes < arena->capacity) 
                   ? limit_bytes : arena->capacity;

    // 1. Deklarasikan variabel sisa_byte dan slot_mhs
    size_t sisa_byte;
    size_t slot_mhs;

    // 2. MASUKKAN RUMUS PERHITUNGANNYA DI SINI (Sebelum Printf)
    sisa_byte = arena_remaining(arena);
    slot_mhs  = sisa_byte / 28;

    /* ---- Header ---- */
    printf("\n");
    printf(COLOR_CYAN "╭───" COLOR_BOLD COLOR_GREEN "[ ARENA MEMORY DUMP ]" COLOR_RESET COLOR_CYAN "──────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│                                                      │\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Kapasitas    : " COLOR_YELLOW "%6zu byte(s)" COLOR_RESET COLOR_CYAN "                         │\n" COLOR_RESET,
           arena->capacity);
    printf(COLOR_CYAN "│" COLOR_RESET "  Terpakai     : " COLOR_GREEN "%6zu byte(s)" COLOR_RESET "  (%5.1f%%)" COLOR_CYAN "               │\n" COLOR_RESET,
           arena->used, arena_usage_percent(arena));
    printf(COLOR_CYAN "│" COLOR_RESET "  Sisa         : " COLOR_GREEN "%6zu byte(s)" COLOR_RESET COLOR_CYAN "                         │\n" COLOR_RESET,
           arena_remaining(arena));
    printf(COLOR_CYAN "│" COLOR_RESET "  Jml Alokasi  : " COLOR_YELLOW "%6zu" COLOR_RESET COLOR_CYAN "                                 │\n" COLOR_RESET,
           arena->alloc_count);
    printf(COLOR_CYAN "│" COLOR_RESET "  Jml Mhs      : " COLOR_GREEN "%6zu" COLOR_RESET COLOR_CYAN "                                 │\n" COLOR_RESET,
           jumlah_mhs);
    printf(COLOR_CYAN "│" COLOR_RESET "  Sisa Slot Mhs: " COLOR_YELLOW "%6zu data" COLOR_RESET COLOR_CYAN "                            │\n" COLOR_RESET,
           slot_mhs);
    printf(COLOR_CYAN "├──────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Legenda:                                            " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_GRAY "     ..   " COLOR_RESET "= bebas / unused                            " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_GREEN "    [##]  " COLOR_RESET "= byte terpakai (hex)                       " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RED "    [X]   " COLOR_RESET "= padding alignment                         " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_MAGENTA COLOR_BOLD "     ||   " COLOR_RESET "= batas area terpakai                       " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰──────────────────────────────────────────────────────╯\n" COLOR_RESET);

    /* ---- Grid header kolom ---- */
    printf("\n  " COLOR_BOLD "Offset" COLOR_RESET "  |");
    for (size_t col = 0; col < bytes_per_row; col++) {
        printf(COLOR_YELLOW " %02zu " COLOR_RESET, col);
    }
    printf(" | " COLOR_BOLD "ASCII" COLOR_RESET "\n");

    /* Garis pemisah */
    printf(COLOR_CYAN "──────────┼" COLOR_RESET);
    for (size_t col = 0; col < bytes_per_row; col++) {
        printf(COLOR_CYAN "────" COLOR_RESET);
    }
    printf(COLOR_CYAN "─┼────────\n" COLOR_RESET);

    /* ---- Baris-baris grid ---- */
    for (size_t row = 0; row * bytes_per_row < total; row++) {
        size_t row_offset = row * bytes_per_row;
        printf("  " COLOR_MAGENTA "0x%04zx" COLOR_RESET "  |", row_offset);

        for (size_t col = 0; col < bytes_per_row; col++) {
            size_t idx = row_offset + col;
            if (idx >= total) {
                printf("    ");
                continue;
            }

            uint8_t byte = arena->buffer[idx];

            if (idx == arena->used) {
                /* Penanda batas area terpakai */
                printf(COLOR_MAGENTA COLOR_BOLD " || " COLOR_RESET);
            } else if (idx < arena->used) {
                if (byte == 0xAB) {
                    /* Padding */
                    printf(COLOR_RED "[X] " COLOR_RESET);
                } else {
                    /* Data dengan kurung siku */
                    printf(COLOR_GREEN "[%02X]" COLOR_RESET, byte);
                }
            } else {
                /* Area bebas dibuat sangat simpel (titik berjarak) */
                printf(COLOR_GRAY " .. " COLOR_RESET);
            }
        }

        /* Kolom representasi ASCII di sisi kanan */
        printf(" | ");
        for (size_t col = 0; col < bytes_per_row; col++) {
            size_t idx = row_offset + col;
            if (idx >= total) break;
            uint8_t byte = arena->buffer[idx];
            
            /* Cetak karakter ASCII yang bisa dibaca, lainnya '.' */
            printf("%c", (byte >= 0x20 && byte <= 0x7E) ? (char)byte : '.');
        }
        printf("\n");
    }
    
    if (total < arena->capacity) {
        printf("  ... (dump dibatasi %zu byte dari total %zu byte) ...\n", total, arena->capacity);
    }

    printf("\n");
}

void arena_stats(const Arena *arena)
{
    if (!arena) return;
    size_t remaining = arena->capacity - arena->used;

    printf("\n");

    double efficiency = 0.0;
    if (arena->capacity > 0) {
        efficiency = ((double)arena->used / arena->capacity) * 100.0;
    }

    printf(COLOR_CYAN "╭───" COLOR_BOLD COLOR_GREEN "[ STATISTIK ARENA ]" COLOR_RESET COLOR_CYAN "───────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Kapasitas Total : " COLOR_YELLOW "%-38zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, arena->capacity);
    printf(COLOR_CYAN "│" COLOR_RESET "  Memori Terpakai : " COLOR_GREEN "%-38zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, arena->used);
    printf(COLOR_CYAN "│" COLOR_RESET "  Sisa Memori     : " COLOR_GREEN "%-38zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, remaining);
    printf(COLOR_CYAN "│" COLOR_RESET "  Jumlah Alokasi  : " COLOR_YELLOW "%-38zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, arena->alloc_count);
    
    /* --- MEMORY GAUGE (Btop Style) --- */
    printf(COLOR_CYAN "│" COLOR_RESET "  Mem Gauge       : [");
    int bar_len = 30;
    int fill = (int)(efficiency / 100.0 * bar_len);
    for (int i = 0; i < bar_len; i++) {
        if (i < fill) printf(COLOR_GREEN "█");
        else printf(COLOR_GRAY "░");
    }
    printf(COLOR_RESET COLOR_CYAN "] %5.1f%%" COLOR_CYAN " │\n" COLOR_RESET, efficiency);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
}