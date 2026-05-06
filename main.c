/*
 * main.c  —  Program Utama & Pengujian
 * Penugasan Akhir Struktur Data 2026
 */

#include "arena.h"
#include "arena_array.h"
#include "arena_list.h"
#include "arena_stack.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* =========================================================
 * STRUKTUR DATA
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
 * FUNGSI CALLBACK (PRINT)
 * ========================================================= */

static void print_mahasiswa(const void *data) {
    const Mahasiswa *m = (const Mahasiswa *)data;
    printf("ID: %-7d | IPK: %.2f | Nama: %s", m->id, m->ipk, m->nama);
}

static void print_matkul(const void *data) {
    const MataKuliah *mk = (const MataKuliah *)data;
    printf("Kode: %-6s | SKS: %d | Nilai: %.1f", mk->kode, mk->sks, mk->nilai);
}

static void print_berkas(const void *data) {
    const Mahasiswa *m = (const Mahasiswa *)data;
    printf("Berkas Tugas - %s", m->nama);
}

static void traversal_cb_matkul(size_t index, arena_offset_t node_offset, const void *data) {
    const MataKuliah *mk = (const MataKuliah *)data;
    printf("  [%zu] node_offset: 0x%04tx | Kode: %-6s | SKS: %d | Nilai: %.1f\n",
           index, node_offset, mk->kode, mk->sks, mk->nilai);
}

static void print_header(const char *judul) {
    printf("\n=================================================================\n");
    printf(" %s\n", judul);
    printf("=================================================================\n");
}

/* =========================================================
 * FUNGSI UTAMA
 * ========================================================= */

int main(void)
{
    printf("=================================================================\n");
    printf(" PENUGASAN AKHIR STRUKTUR DATA 2026\n");
    printf(" Implementasi Struktur Data Berbasis Arena Allocator\n");
    printf("=================================================================\n");

    const size_t KAPASITAS_ARENA = 4096;
    Arena *arena = arena_create(KAPASITAS_ARENA);
    if (!arena) return 1;

    /* --- MINGGU 1 --- */
    print_header("Kondisi Awal Arena (Kosong)");
    arena_dump(arena, 16);

    /* --- MINGGU 2 --- */
    print_header("Alokasi Struktur Data Dasar (Array & Linked List)");

    /* Array */
    ArenaArray arr_mhs = arena_array_create(arena, 5, sizeof(Mahasiswa));
    Mahasiswa data_mhs[] = {
        {2024001, 3.85f, "Andi Pratama"},
        {2024002, 3.72f, "Budi Santoso"},
        {2024003, 3.91f, "Citra Dewi"}
    };
    for (int i = 0; i < 3; i++) {
        arena_array_push(arena, &arr_mhs, &data_mhs[i]);
    }
    arena_array_print(arena, &arr_mhs, print_mahasiswa, "Data Mahasiswa");

    /* Linked List */
    ArenaList list_mk;
    arena_list_init(&list_mk, sizeof(MataKuliah));
    MataKuliah mk_data[] = {{"SD2026", 3, 85.0f}, {"ALG101", 3, 90.5f}};
    for (int i = 0; i < 2; i++) {
        arena_list_push_back(arena, &list_mk, &mk_data[i]);
    }
    arena_list_print(arena, &list_mk, print_matkul, "Data Mata Kuliah");
    
    printf("\n[Log] Melakukan Traversal Linked List:\n");
    arena_list_traverse(arena, &list_mk, traversal_cb_matkul);

    print_header("[Visualisasi] Kondisi Arena Setelah Alokasi Minggu 2");
    arena_dump(arena, 16);

    /* --- MINGGU 3 --- */
    print_header("Eksperimen Struktur Data Tambahan (Stack)");
    printf("[Info] Simulasi Batch Processing menggunakan data array mahasiswa.\n");
    
    ArenaStack tumpukan_berkas = arena_stack_create(arena, 5, sizeof(Mahasiswa));

    printf("\n[Log] Memasukkan data ke dalam Stack (Push)...\n");
    size_t jumlah_mhs = arena_array_length(arena, &arr_mhs);
    
    for (size_t i = 0; i < jumlah_mhs; i++) {
        Mahasiswa *mhs_aktif = (Mahasiswa *)arena_array_get(arena, &arr_mhs, i);
        if (mhs_aktif) {
            arena_stack_push(arena, &tumpukan_berkas, mhs_aktif);
            printf("  -> [Push] Berkas '%s' ditambahkan.\n", mhs_aktif->nama);
        }
    }

    arena_stack_print(arena, &tumpukan_berkas, print_berkas, "Antrean Berkas");

    printf("\n[Log] Memproses data dari Stack (Pop LIFO)...\n");
    Mahasiswa berkas_dinilai;
    
    while (!arena_stack_is_empty(arena, &tumpukan_berkas)) {
        if (arena_stack_pop(arena, &tumpukan_berkas, &berkas_dinilai) == 0) {
            printf("  -> [Pop] Memproses berkas: %-15s (Selesai)\n", berkas_dinilai.nama);
        }
    }

    arena_stack_print(arena, &tumpukan_berkas, print_berkas, "Antrean Berkas (Setelah Proses)");

    /* --- FINAL --- */
    print_header("[Statistik] Evaluasi Akhir Memori Arena");
    printf(" Kapasitas Total : %zu bytes\n", arena->capacity);
    printf(" Memori Terpakai : %zu bytes\n", arena->used);
    printf(" Efisiensi Memori: %.1f%%\n",   arena_usage_percent(arena));
    
    arena_dump(arena, 16);

    arena_destroy(arena);
    printf("\n[Selesai] Memori Arena dibebaskan.\n");
    return 0;
}