#ifndef ARENA_LIST_H
#define ARENA_LIST_H

/*
 * arena_list.h  —  Linked List Berbasis Offset (Arena)
 *
 * Penugasan Akhir Struktur Data 2026
 * Minggu 2: Struktur Data Dasar
 *
 * Setiap node menyimpan field `next` sebagai OFFSET (bukan pointer).
 * Nilai ARENA_INVALID pada `next` berarti akhir list (ekivalen NULL).
 *
 * Layout satu node di dalam arena:
 *   [ ArenaListNode header (next + data_size) | data bytes ]
 *
 * Traversal dilakukan dengan:
 *   current = arena_get(arena, node->next)
 */

#include "arena.h"
#include <stddef.h>

/* =========================================================
 *  TIPE DATA
 * ========================================================= */

/*
 * Header node yang disimpan di dalam arena.
 * Field `next` adalah offset ke node berikutnya, bukan pointer.
 */
typedef struct {
    arena_offset_t next;       /* offset node berikutnya, ARENA_INVALID = tail */
    size_t         data_size;  /* ukuran data yang mengikuti header ini         */
    /* [ data_size bytes data mengikuti tepat setelah struct ini ] */
} ArenaListNode;

/*
 * Handle linked list yang dipegang pemanggil.
 * head_offset: offset ke node pertama (ARENA_INVALID = list kosong).
 * tail_offset: offset ke node terakhir (untuk push O(1)).
 */
typedef struct {
    arena_offset_t head_offset;  /* offset node pertama  */
    arena_offset_t tail_offset;  /* offset node terakhir */
    size_t         length;       /* jumlah node          */
    size_t         elem_size;    /* ukuran data per node */
} ArenaList;

/* =========================================================
 *  API
 * ========================================================= */

/**
 * arena_list_init  — inisialisasi linked list (tidak alokasi node).
 *
 * @param list       handle list yang akan diinisialisasi.
 * @param elem_size  ukuran data setiap elemen (bytes).
 */
void arena_list_init(ArenaList *list, size_t elem_size);

/**
 * arena_list_push_back  — tambah node baru di akhir list.
 *
 * @param arena  arena yang digunakan.
 * @param list   handle list.
 * @param data   pointer ke data yang akan disalin ke node baru.
 * @return       offset node yang baru dibuat, atau ARENA_INVALID jika gagal.
 */
arena_offset_t arena_list_push_back(Arena *arena, ArenaList *list,
                                     const void *data);

/**
 * arena_list_push_front  — tambah node baru di awal list.
 *
 * @param arena  arena yang digunakan.
 * @param list   handle list.
 * @param data   pointer ke data yang akan disalin ke node baru.
 * @return       offset node yang baru dibuat, atau ARENA_INVALID jika gagal.
 */
arena_offset_t arena_list_push_front(Arena *arena, ArenaList *list,
                                      const void *data);

/**
 * arena_list_get  — ambil pointer ke data pada posisi index (O(n)).
 *
 * @param arena  arena yang digunakan.
 * @param list   handle list.
 * @param index  posisi yang diinginkan (0-based).
 * @return       pointer ke data, atau NULL jika tidak ditemukan.
 */
void *arena_list_get(const Arena *arena, const ArenaList *list, size_t index);

/**
 * arena_list_traverse  — traversal seluruh list, panggil callback tiap node.
 *
 * @param arena     arena yang digunakan.
 * @param list      handle list.
 * @param callback  fungsi yang dipanggil untuk setiap node:
 *                    - index: posisi node
 *                    - node_offset: offset node di arena
 *                    - data: pointer ke data node
 */
void arena_list_traverse(const Arena *arena, const ArenaList *list,
                          void (*callback)(size_t index,
                                           arena_offset_t node_offset,
                                           const void *data));

/**
 * arena_list_print  — tampilkan list secara visual dengan panah offset.
 *
 * @param arena      arena yang digunakan.
 * @param list       handle list.
 * @param print_data fungsi untuk mencetak isi data satu node (boleh NULL).
 * @param label      label untuk tampilan.
 */
void arena_list_print(const Arena *arena, const ArenaList *list,
                       void (*print_data)(const void *data),
                       const char *label);

#endif /* ARENA_LIST_H */
