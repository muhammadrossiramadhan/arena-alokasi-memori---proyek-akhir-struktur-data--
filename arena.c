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
        fprintf(stderr, "[arena] ERROR: capacity tidak boleh 0.\n");
        return NULL;
    }

    /* Alokasi struktur Arena dan buffer sekaligus dalam satu blok
     * agar cache-friendly dan mengurangi fragmentasi. */
    Arena *arena = (Arena *)malloc(sizeof(Arena) + capacity);
    if (!arena) {
        fprintf(stderr, "[arena] ERROR: malloc gagal (OOM).\n");
        return NULL;
    }

    /* Buffer berada tepat setelah struct Arena di memori. */
    uint8_t *buffer = (uint8_t *)(arena + 1);
    arena_init(arena, buffer, capacity);

    printf("[arena] Arena berhasil dibuat. Kapasitas: %zu byte(s).\n",
           capacity);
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
        fprintf(stderr, "[arena] PERINGATAN: arena_alloc dipanggil dengan size 0.\n");
        return ARENA_INVALID;
    }

    /* Hitung offset awal yang sudah di-align. */
    size_t aligned_offset = ALIGN_UP(arena->used, ARENA_ALIGNMENT);

    /* Periksa apakah cukup ruang. */
    if (aligned_offset + size > arena->capacity) {
        fprintf(stderr,
                "[arena] ERROR: Arena penuh! "
                "Diminta %zu byte, tersisa %zu byte (setelah alignment).\n",
                size,
                arena->capacity > aligned_offset
                    ? arena->capacity - aligned_offset
                    : 0);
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
        fprintf(stderr,
                "[arena] ERROR: arena_get dipanggil dengan offset tidak valid: %td\n",
                offset);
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

    printf("[arena] Arena berhasil di-reset. Semua offset tidak lagi valid.\n");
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
    printf("[arena] Arena dihancurkan.\n");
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
 *  VISUALISASI: arena_dump
 * ========================================================= */

/*
 * Legenda karakter di grid:
 *   '00'          byte bernilai 0x00 (free/unused)
 *   nilai hex     byte berisi data (dialokasikan)
 *   'AB'          byte padding alignment
 */
void arena_dump(const Arena *arena, size_t bytes_per_row)
{
    assert(arena != NULL && "arena tidak boleh NULL");

    if (bytes_per_row == 0) bytes_per_row = 16;

    size_t total = arena->capacity;

    /* ---- Header ---- */
    printf("\n");
    printf("╔══════════════════════════════════════════════════════╗\n");
    printf("║              ARENA MEMORY DUMP                      ║\n");
    printf("╠══════════════════════════════════════════════════════╣\n");
    printf("║  Kapasitas    : %6zu byte(s)                        ║\n",
           arena->capacity);
    printf("║  Terpakai     : %6zu byte(s)  (%5.1f%%)              ║\n",
           arena->used, arena_usage_percent(arena));
    printf("║  Sisa         : %6zu byte(s)                        ║\n",
           arena_remaining(arena));
    printf("║  Jml Alokasi  : %6zu                                ║\n",
           arena->alloc_count);
    printf("╠══════════════════════════════════════════════════════╣\n");
    printf("║  Legenda:                                            ║\n");
    printf("║    [  00  ]  = bebas / zero                          ║\n");
    printf("║    [ data ]  = byte terpakai (hex)                   ║\n");
    printf("║    [  AB  ]  = padding alignment                     ║\n");
    printf("║    [  ##  ]  = batas area terpakai                   ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n");

    /* ---- Grid header kolom ---- */
    printf("\n  Offset  |");
    for (size_t col = 0; col < bytes_per_row; col++) {
        printf(" +%02zu |", col);
    }
    printf("\n");

    /* Garis pemisah */
    printf("----------+");
    for (size_t col = 0; col < bytes_per_row; col++) {
        printf("-----+");
    }
    printf("\n");

    /* ---- Baris-baris grid ---- */
    for (size_t row = 0; row * bytes_per_row < total; row++) {
        size_t row_offset = row * bytes_per_row;
        printf("  0x%04zx  |", row_offset);

        for (size_t col = 0; col < bytes_per_row; col++) {
            size_t idx = row_offset + col;
            if (idx >= total) {
                printf("     |");
                continue;
            }

            uint8_t byte = arena->buffer[idx];

            if (idx == arena->used) {
                /* Penanda batas area terpakai */
                printf(" [##]|");
            } else if (idx < arena->used) {
                if (byte == 0xAB) {
                    /* Padding */
                    printf(" [AB]|");
                } else {
                    /* Data */
                    printf(" [%02X] |", byte);
                    /* Koreksi: format ulang agar kolom tetap rata */
                }
            } else {
                /* Area bebas */
                printf(" [  ]|");
            }
        }

        /* Kolom representasi ASCII di sisi kanan */
        printf("  ");
        for (size_t col = 0; col < bytes_per_row; col++) {
            size_t idx = row_offset + col;
            if (idx >= total) break;
            uint8_t byte = arena->buffer[idx];
            /* Cetak karakter ASCII yang bisa dibaca, lainnya '.' */
            printf("%c", (byte >= 0x20 && byte <= 0x7E) ? (char)byte : '.');
        }
        printf("\n");
    }

    printf("\n");
}
