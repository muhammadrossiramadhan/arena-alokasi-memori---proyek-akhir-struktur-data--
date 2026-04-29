/*
 * main.c  —  Demo Minggu 1: Arena Allocator (Fondasi)
 *
 * Penugasan Akhir Struktur Data 2026
 *
 * Program ini mendemonstrasikan:
 *   1. Inisialisasi arena (kondisi kosong)
 *   2. Beberapa alokasi menggunakan arena_alloc
 *   3. Akses data menggunakan arena_get
 *   4. Visualisasi kondisi memori menggunakan arena_dump
 *   5. Reset arena (O(1)) dan verifikasi kondisi kembali kosong
 */

#include "arena.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>

/* =========================================================
 *  TIPE DATA CONTOH
 * ========================================================= */

/* Struktur sederhana yang akan disimpan di dalam arena. */
typedef struct {
    int   id;
    float nilai;
    char  nama[16];
} Mahasiswa;

typedef struct {
    int x;
    int y;
    int z;
} Vektor3D;

/* =========================================================
 *  FUNGSI BANTU
 * ========================================================= */

static void cetak_separator(const char *judul)
{
    printf("\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  %s\n", judul);
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
}

/* =========================================================
 *  MAIN
 * ========================================================= */

int main(void)
{
    printf("╔══════════════════════════════════════════════════════╗\n");
    printf("║   DEMO ARENA ALLOCATOR — MINGGU 1                   ║\n");
    printf("║   Struktur Data 2026                                 ║\n");
    printf("╚══════════════════════════════════════════════════════╝\n");

    /* --------------------------------------------------------
     * TAHAP 1: Buat arena dengan kapasitas 256 byte
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 1: Inisialisasi Arena");

    const size_t KAPASITAS = 256;
    Arena *arena = arena_create(KAPASITAS);

    if (!arena) {
        fprintf(stderr, "Gagal membuat arena. Program berhenti.\n");
        return 1;
    }

    /* --------------------------------------------------------
     * TAHAP 2: Tampilkan kondisi awal (kosong)
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 2: Kondisi Awal Arena (Kosong)");

    printf("Kapasitas   : %zu byte\n", arena->capacity);
    printf("Terpakai    : %zu byte\n", arena->used);
    printf("Sisa        : %zu byte\n", arena_remaining(arena));
    printf("Penggunaan  : %.1f%%\n", arena_usage_percent(arena));

    arena_dump(arena, 16);

    /* --------------------------------------------------------
     * TAHAP 3: Alokasi data ke dalam arena
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 3: Alokasi Data ke Arena");

    /* --- Alokasi 1: integer tunggal --- */
    arena_offset_t off_angka = arena_alloc(arena, sizeof(int));
    if (off_angka == ARENA_INVALID) {
        fprintf(stderr, "Alokasi integer gagal!\n");
        arena_destroy(arena);
        return 1;
    }
    int *angka = (int *)arena_get(arena, off_angka);
    *angka = 42;
    printf("[Alokasi 1] int  -> offset=%td, nilai=%d\n", off_angka, *angka);

    /* --- Alokasi 2: Vektor3D --- */
    arena_offset_t off_vec = arena_alloc(arena, sizeof(Vektor3D));
    if (off_vec == ARENA_INVALID) {
        fprintf(stderr, "Alokasi Vektor3D gagal!\n");
        arena_destroy(arena);
        return 1;
    }
    Vektor3D *v = (Vektor3D *)arena_get(arena, off_vec);
    v->x = 10;
    v->y = 20;
    v->z = 30;
    printf("[Alokasi 2] Vektor3D -> offset=%td, nilai=(%d,%d,%d)\n",
           off_vec, v->x, v->y, v->z);

    /* --- Alokasi 3: struct Mahasiswa --- */
    arena_offset_t off_mhs = arena_alloc(arena, sizeof(Mahasiswa));
    if (off_mhs == ARENA_INVALID) {
        fprintf(stderr, "Alokasi Mahasiswa gagal!\n");
        arena_destroy(arena);
        return 1;
    }
    Mahasiswa *mhs = (Mahasiswa *)arena_get(arena, off_mhs);
    mhs->id    = 2024001;
    mhs->nilai = 92.5f;
    strncpy(mhs->nama, "Andi Pratama", sizeof(mhs->nama) - 1);
    printf("[Alokasi 3] Mahasiswa -> offset=%td, id=%d, nilai=%.1f, nama=%s\n",
           off_mhs, mhs->id, mhs->nilai, mhs->nama);

    /* --- Alokasi 4: array 8 byte --- */
    arena_offset_t off_arr = arena_alloc(arena, 8 * sizeof(uint8_t));
    if (off_arr == ARENA_INVALID) {
        fprintf(stderr, "Alokasi array gagal!\n");
        arena_destroy(arena);
        return 1;
    }
    uint8_t *arr = (uint8_t *)arena_get(arena, off_arr);
    for (int i = 0; i < 8; i++) arr[i] = (uint8_t)(0x10 + i);
    printf("[Alokasi 4] uint8_t[8] -> offset=%td, isi: ", off_arr);
    for (int i = 0; i < 8; i++) printf("%02X ", arr[i]);
    printf("\n");

    /* --------------------------------------------------------
     * TAHAP 4: Tampilkan kondisi arena setelah alokasi
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 4: Kondisi Arena Setelah Alokasi");

    printf("Kapasitas   : %zu byte\n", arena->capacity);
    printf("Terpakai    : %zu byte\n", arena->used);
    printf("Sisa        : %zu byte\n", arena_remaining(arena));
    printf("Penggunaan  : %.1f%%\n", arena_usage_percent(arena));
    printf("Jml Alokasi : %zu\n", arena->alloc_count);

    arena_dump(arena, 16);

    /* --------------------------------------------------------
     * TAHAP 5: Uji arena_get — akses ulang via offset
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 5: Verifikasi arena_get via Offset");

    int      *baca_angka = (int *)     arena_get(arena, off_angka);
    Vektor3D *baca_vec   = (Vektor3D *)arena_get(arena, off_vec);
    Mahasiswa *baca_mhs  = (Mahasiswa *)arena_get(arena, off_mhs);

    printf("Offset %td -> int       = %d\n",      off_angka, *baca_angka);
    printf("Offset %td -> Vektor3D = (%d,%d,%d)\n",
           off_vec, baca_vec->x, baca_vec->y, baca_vec->z);
    printf("Offset %td -> Mahasiswa: id=%d, nama=%s, nilai=%.1f\n",
           off_mhs, baca_mhs->id, baca_mhs->nama, baca_mhs->nilai);

    /* Uji offset tidak valid */
    printf("\nUji offset tidak valid (offset = 9999):\n");
    void *invalid = arena_get(arena, 9999);
    printf("Hasil arena_get(9999) = %s\n", invalid == NULL ? "NULL (benar)" : "tidak NULL (salah)");

    /* --------------------------------------------------------
     * TAHAP 6: Reset arena — kembali ke kondisi kosong (O(1))
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 6: Reset Arena (O(1))");

    arena_reset(arena);

    printf("Setelah reset:\n");
    printf("Kapasitas   : %zu byte\n", arena->capacity);
    printf("Terpakai    : %zu byte\n", arena->used);
    printf("Sisa        : %zu byte\n", arena_remaining(arena));
    printf("Penggunaan  : %.1f%%\n", arena_usage_percent(arena));

    arena_dump(arena, 16);

    /* --------------------------------------------------------
     * TAHAP 7: Alokasi baru setelah reset
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 7: Alokasi Baru Setelah Reset");

    arena_offset_t off_baru = arena_alloc(arena, sizeof(double));
    if (off_baru != ARENA_INVALID) {
        double *d = (double *)arena_get(arena, off_baru);
        *d = 3.14159265358979;
        printf("Alokasi double setelah reset -> offset=%td, nilai=%.10f\n",
               off_baru, *d);
    }

    /* --------------------------------------------------------
     * TAHAP 8: Uji arena penuh (edge case)
     * -------------------------------------------------------- */
    cetak_separator("TAHAP 8: Uji Arena Penuh (Edge Case)");

    arena_reset(arena);
    printf("Arena direset. Mengisi arena hingga penuh...\n\n");

    int    alokasi_berhasil = 0;
    size_t ukuran_blok      = 32;

    while (1) {
        arena_offset_t off = arena_alloc(arena, ukuran_blok);
        if (off == ARENA_INVALID) break;
        alokasi_berhasil++;
    }

    printf("\nTotal alokasi berhasil : %d blok @ %zu byte\n",
           alokasi_berhasil, ukuran_blok);
    printf("Terpakai               : %zu / %zu byte\n",
           arena->used, arena->capacity);

    /* --------------------------------------------------------
     * PENUTUP
     * -------------------------------------------------------- */
    cetak_separator("PENUTUP");

    arena_destroy(arena);
    printf("\nProgram selesai. Semua memori telah dibebaskan.\n\n");

    return 0;
}
