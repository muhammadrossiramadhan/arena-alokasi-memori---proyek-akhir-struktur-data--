/*
 * main.c  —  Demo Minggu 2: Struktur Data Dasar
 *
 * Penugasan Akhir Struktur Data 2026
 *
 * Program ini mendemonstrasikan:
 *   1. Array kontigu di dalam arena
 *   2. Linked list berbasis offset di dalam arena
 *   3. Visualisasi arena_dump setelah seluruh alokasi
 */

#include "arena.h"
#include "arena_array.h"
#include "arena_list.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* =========================================================
 *  TIPE DATA CONTOH
 * ========================================================= */

typedef struct {
    int   id;
    float ipk;
    char  nama[20];
} Mahasiswa;

typedef struct {
    char  kode[8];
    int   sks;
    float nilai;
} MataKuliah;

/* =========================================================
 *  FUNGSI CETAK (callback)
 * ========================================================= */

static void print_mahasiswa(const void *data)
{
    const Mahasiswa *m = (const Mahasiswa *)data;
    printf("id=%-7d ipk=%.2f nama=%s", m->id, m->ipk, m->nama);
}

static void print_matkul(const void *data)
{
    const MataKuliah *mk = (const MataKuliah *)data;
    printf("kode=%-6s sks=%d nilai=%.1f", mk->kode, mk->sks, mk->nilai);
}

static void traversal_cb_mahasiswa(size_t index, arena_offset_t node_offset,
                                    const void *data)
{
    const Mahasiswa *m = (const Mahasiswa *)data;
    printf("  [%zu] node@0x%04tx  ->  id=%d, nama=%-15s, ipk=%.2f\n",
           index, node_offset, m->id, m->nama, m->ipk);
}

static void traversal_cb_matkul(size_t index, arena_offset_t node_offset,
                                 const void *data)
{
    const MataKuliah *mk = (const MataKuliah *)data;
    printf("  [%zu] node@0x%04tx  ->  kode=%-6s, sks=%d, nilai=%.1f\n",
           index, node_offset, mk->kode, mk->sks, mk->nilai);
}

/* =========================================================
 *  HELPER
 * ========================================================= */

static void cetak_separator(const char *judul)
{
    printf("\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  %s\n", judul);
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
}

/* =========================================================
 *  MAIN
 * ========================================================= */

int main(void)
{
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║   DEMO MINGGU 2: STRUKTUR DATA DASAR BERBASIS ARENA          ║\n");
    printf("║   Struktur Data 2026                                          ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");

    const size_t KAPASITAS = 1024;
    Arena *arena = arena_create(KAPASITAS);
    if (!arena) return 1;

    /* ===========================================================
     * BAGIAN A — ARRAY KONTIGU DALAM ARENA
     * =========================================================== */

    cetak_separator("BAGIAN A: Array Kontigu dalam Arena");

    printf("\n>> Membuat array Mahasiswa (kapasitas 5 elemen)...\n");
    ArenaArray arr_mhs = arena_array_create(arena, 5, sizeof(Mahasiswa));

    Mahasiswa data_mhs[] = {
        {2024001, 3.85f, "Andi Pratama"},
        {2024002, 3.72f, "Budi Santoso"},
        {2024003, 3.91f, "Citra Dewi"},
        {2024004, 3.60f, "Dani Kurnia"},
    };

    printf("\n>> Mengisi array dengan arena_array_push...\n");
    for (int i = 0; i < 4; i++)
        arena_array_push(arena, &arr_mhs, &data_mhs[i]);

    arena_array_print(arena, &arr_mhs, print_mahasiswa, "Daftar Mahasiswa");

    printf("\n>> Uji arena_array_get(index=1):\n");
    Mahasiswa *baca = (Mahasiswa *)arena_array_get(arena, &arr_mhs, 1);
    if (baca)
        printf("   Berhasil: id=%d, nama=%s, ipk=%.2f\n",
               baca->id, baca->nama, baca->ipk);

    printf("\n>> Uji arena_array_set(index=1, ipk=3.99):\n");
    Mahasiswa updated = {2024002, 3.99f, "Budi Santoso"};
    arena_array_set(arena, &arr_mhs, 1, &updated);
    baca = (Mahasiswa *)arena_array_get(arena, &arr_mhs, 1);
    if (baca)
        printf("   Setelah update: id=%d, nama=%s, ipk=%.2f\n",
               baca->id, baca->nama, baca->ipk);

    printf("\n>> Membuat array int (kapasitas 6 elemen)...\n");
    ArenaArray arr_int = arena_array_create(arena, 6, sizeof(int));
    int angka[] = {10, 20, 30, 40, 50, 60};
    for (int i = 0; i < 6; i++)
        arena_array_push(arena, &arr_int, &angka[i]);

    arena_array_print(arena, &arr_int, NULL, "Array Integer");

    cetak_separator("Kondisi Arena Setelah Alokasi Array");
    printf("Terpakai: %zu / %zu byte (%.1f%%)\n",
           arena->used, arena->capacity, arena_usage_percent(arena));
    arena_dump(arena, 16);

    /* ===========================================================
     * BAGIAN B — LINKED LIST BERBASIS OFFSET
     * =========================================================== */

    cetak_separator("BAGIAN B: Linked List Berbasis Offset");

    printf("\n>> Inisialisasi linked list MataKuliah...\n");
    ArenaList list_mk;
    arena_list_init(&list_mk, sizeof(MataKuliah));

    MataKuliah mk_data[] = {
        {"SD2026",  3, 85.0f},
        {"ALG101",  3, 90.5f},
        {"OS201",   3, 78.0f},
        {"NET301",  2, 88.5f},
    };

    printf("\n>> push_back 4 mata kuliah...\n");
    for (int i = 0; i < 4; i++)
        arena_list_push_back(arena, &list_mk, &mk_data[i]);

    arena_list_print(arena, &list_mk, print_matkul, "Mata Kuliah");

    printf("\n>> Traversal via arena_list_traverse (callback):\n");
    arena_list_traverse(arena, &list_mk, traversal_cb_matkul);

    printf("\n>> push_front elemen baru di awal list...\n");
    MataKuliah mk_baru = {"MATH01", 4, 92.0f};
    arena_list_push_front(arena, &list_mk, &mk_baru);
    arena_list_print(arena, &list_mk, print_matkul, "Mata Kuliah (setelah push_front)");

    printf("\n>> Inisialisasi linked list Mahasiswa...\n");
    ArenaList list_mhs;
    arena_list_init(&list_mhs, sizeof(Mahasiswa));
    for (int i = 0; i < 4; i++)
        arena_list_push_back(arena, &list_mhs, &data_mhs[i]);

    arena_list_print(arena, &list_mhs, print_mahasiswa, "Mahasiswa (Linked List)");

    printf("\n>> Traversal via arena_list_traverse:\n");
    arena_list_traverse(arena, &list_mhs, traversal_cb_mahasiswa);

    printf("\n>> Uji arena_list_get(index=2):\n");
    MataKuliah *mk_get = (MataKuliah *)arena_list_get(arena, &list_mk, 2);
    if (mk_get)
        printf("   index=2 -> kode=%s, sks=%d, nilai=%.1f\n",
               mk_get->kode, mk_get->sks, mk_get->nilai);

    /* ===========================================================
     * BAGIAN C — VISUALISASI AKHIR
     * =========================================================== */

    cetak_separator("BAGIAN C: Visualisasi Arena Setelah Semua Alokasi");
    printf("Kapasitas  : %zu byte\n", arena->capacity);
    printf("Terpakai   : %zu byte\n", arena->used);
    printf("Sisa       : %zu byte\n", arena_remaining(arena));
    printf("Penggunaan : %.1f%%\n",   arena_usage_percent(arena));
    printf("Jml Alokasi: %zu\n",      arena->alloc_count);
    arena_dump(arena, 16);

    cetak_separator("PENUTUP");
    arena_destroy(arena);
    printf("Program selesai. Semua memori telah dibebaskan.\n\n");
    return 0;
}
