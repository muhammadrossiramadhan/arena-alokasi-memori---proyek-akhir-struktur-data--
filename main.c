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
#include <stdlib.h>
#include <time.h>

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

    /* --- MINGGU 4 --- */
    print_header("MINGGU 4: Eksperimen Kinerja & Analisis Arena");

    /* 1. Perilaku Saat Kapasitas Penuh */
    printf("\n[1] Eksperimen Kapasitas Penuh (OOM Handling)\n");
    Arena *small_arena = arena_create(64);
    printf("  -> Mengalokasikan 40 byte pada arena berkapasitas 64 byte...\n");
    arena_alloc(small_arena, 40);
    printf("  -> Mengalokasikan 30 byte tambahan (seharusnya gagal)...\n");
    arena_offset_t off = arena_alloc(small_arena, 30);
    if (off == ARENA_INVALID) {
        printf("  -> [Berhasil] Arena menolak alokasi, mengembalikan ARENA_INVALID.\n");
    }
    arena_destroy(small_arena);

    /* 2, 3, & 4. Malloc vs Arena, O(1) Reset, & Cache Locality */
    printf("\n[2, 3, 4] Eksperimen Benchmark: Malloc vs Arena (1 Juta Elemen)\n");
    size_t N = 1000000;
    typedef struct { int data[4]; } BenchNode; /* 16 bytes per elemen */
    
    clock_t start, end;
    double t_malloc_alloc, t_malloc_trav, t_malloc_free;
    double t_arena_alloc,  t_arena_trav,  t_arena_reset;

    /* --- Tes Malloc Stdr --- */
    BenchNode **ptrs = (BenchNode **)malloc(N * sizeof(BenchNode *));
    
    start = clock();
    for (size_t i = 0; i < N; i++) {
        ptrs[i] = (BenchNode *)malloc(sizeof(BenchNode));
        ptrs[i]->data[0] = (int)i;
    }
    end = clock();
    t_malloc_alloc = ((double)(end - start)) / CLOCKS_PER_SEC;

    start = clock();
    volatile long sum_malloc = 0;
    for (size_t i = 0; i < N; i++) sum_malloc += ptrs[i]->data[0];
    end = clock();
    t_malloc_trav = ((double)(end - start)) / CLOCKS_PER_SEC;

    start = clock();
    for (size_t i = 0; i < N; i++) free(ptrs[i]);
    free(ptrs);
    end = clock();
    t_malloc_free = ((double)(end - start)) / CLOCKS_PER_SEC;

    /* --- Tes Arena Allocator --- */
    Arena *bench_arena = arena_create(N * sizeof(BenchNode) + 1024); // Ekstra padding
    start = clock();
    for (size_t i = 0; i < N; i++) {
        arena_offset_t o = arena_alloc(bench_arena, sizeof(BenchNode));
        BenchNode *n = (BenchNode *)arena_get(bench_arena, o);
        n->data[0] = (int)i;
    }
    end = clock();
    t_arena_alloc = ((double)(end - start)) / CLOCKS_PER_SEC;

    start = clock();
    volatile long sum_arena = 0;
    uint8_t *base = bench_arena->buffer;
    for (size_t i = 0; i < N; i++) {
        BenchNode *n = (BenchNode *)(base + (i * sizeof(BenchNode)));
        sum_arena += n->data[0];
    }
    end = clock();
    t_arena_trav = ((double)(end - start)) / CLOCKS_PER_SEC;

    start = clock();
    arena_reset(bench_arena);
    end = clock();
    t_arena_reset = ((double)(end - start)) / CLOCKS_PER_SEC;
    arena_destroy(bench_arena);

    printf("\n  [Tabel Hasil Komparasi (Detik)]\n");
    printf("  | Operasi          | Malloc & Free | Arena Allocator |\n");
    printf("  |------------------|---------------|-----------------|\n");
    printf("  | Alokasi          | %9.4f s   | %9.4f s     |\n", t_malloc_alloc, t_arena_alloc);
    printf("  | Traversal(Cache) | %9.4f s   | %9.4f s     |\n", t_malloc_trav, t_arena_trav);
    printf("  | Pembebasan/Reset | %9.4f s   | %9.4f s     |\n", t_malloc_free, t_arena_reset);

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