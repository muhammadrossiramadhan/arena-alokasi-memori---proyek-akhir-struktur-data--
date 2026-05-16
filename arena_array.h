#ifndef ARENA_ARRAY_H
#define ARENA_ARRAY_H

/*
 * arena_array.h  —  Array Kontigu Berbasis Arena
 *
 * Penugasan Akhir Struktur Data 2026
 * Minggu 2: Struktur Data Dasar
 *
 * Array ini sepenuhnya hidup di dalam arena.
 * Tidak ada malloc/free pada level struktur data.
 * Semua "pointer" ke elemen direpresentasikan sebagai offset.
 *
 * Layout di dalam arena:
 *   [ ArenaArrayHeader | elem[0] | elem[1] | ... | elem[n-1] ]
 *   ^                  ^
 *   offset header      offset data (= header_offset + sizeof(ArenaArrayHeader))
 */

#include "arena.h"
#include <stddef.h>

/* =========================================================
 *  TIPE DATA
 * ========================================================= */

/*
 * Header metadata yang disimpan di dalam arena,
 * tepat sebelum blok elemen.
 */
typedef struct {
    size_t         capacity;     /* kapasitas maks (jumlah elemen)  */
    size_t         length;       /* jumlah elemen yang terisi        */
    size_t         elem_size;    /* ukuran satu elemen (bytes)       */
    arena_offset_t data_offset;  /* offset ke blok elemen pertama    */
} ArenaArrayHeader;

/*
 * Handle yang dipegang pemanggil.
 * Berisi offset ke header, bukan pointer langsung.
 */
typedef struct {
    arena_offset_t header_offset; /* offset ke ArenaArrayHeader di arena */
} ArenaArray;

/* =========================================================
 *  API
 * ========================================================= */

/**
 * arena_array_create  — buat array baru di dalam arena.
 *
 * @param arena      arena yang digunakan.
 * @param capacity   jumlah elemen maksimal.
 * @param elem_size  ukuran satu elemen dalam bytes.
 * @return           ArenaArray handle (header_offset == ARENA_INVALID jika gagal).
 */
ArenaArray arena_array_create(Arena *arena, size_t capacity, size_t elem_size);

/**
 * arena_array_push  — tambah elemen di akhir array.
 *
 * @param arena  arena yang digunakan.
 * @param arr    handle array.
 * @param elem   pointer ke data elemen yang akan disalin.
 * @return       0 = sukses, -1 = penuh atau gagal.
 */
int arena_array_push(Arena *arena, ArenaArray *arr, const void *elem);

/**
 * arena_array_get  — ambil pointer ke elemen pada indeks tertentu.
 *
 * @param arena  arena yang digunakan.
 * @param arr    handle array.
 * @param index  indeks elemen (0-based).
 * @return       pointer ke elemen, atau NULL jika indeks out-of-range.
 */
void *arena_array_get(const Arena *arena, const ArenaArray *arr, size_t index);

/**
 * arena_array_set  — tulis elemen pada indeks tertentu.
 *
 * @param arena  arena yang digunakan.
 * @param arr    handle array.
 * @param index  indeks elemen (0-based).
 * @param elem   pointer ke data yang akan disalin.
 * @return       0 = sukses, -1 = gagal.
 */
int arena_array_set(Arena *arena, ArenaArray *arr, size_t index, const void *elem);

/**
 * arena_array_length  — jumlah elemen yang sudah terisi.
 */
size_t arena_array_length(const Arena *arena, const ArenaArray *arr);

/**
 * arena_array_data_offset  — ambil offset data elemen dari arena array.
 *
 * @param arena  arena yang digunakan.
 * @param arr    handle array.
 */
arena_offset_t arena_array_data_offset(const Arena *arena, const ArenaArray *arr);

/**
 * arena_array_print  — tampilkan isi array beserta offset setiap elemen.
 *
 * @param arena      arena yang digunakan.
 * @param arr        handle array.
 * @param print_elem fungsi callback untuk mencetak satu elemen (boleh NULL).
 * @param label      label nama array untuk tampilan.
 */
void arena_array_print(const Arena *arena, const ArenaArray *arr,
                       void (*print_elem)(const void *elem), const char *label);

#endif /* ARENA_ARRAY_H */
