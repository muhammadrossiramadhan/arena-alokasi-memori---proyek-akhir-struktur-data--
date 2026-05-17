#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>   /* size_t */
#include <stdint.h>   /* uint8_t, uintptr_t */

/* =========================================================
 *  KONSTANTA & KONFIGURASI
 * ========================================================= */

#define ARENA_ALIGNMENT     8          /* alignment default (bytes) */
#define ARENA_INVALID      -1          /* sentinel: offset tidak valid */

/* --- PALET WARNA ANSI (UNTUK BEAUTIFICATION TERMINAL) --- */
#define COLOR_RESET   "\x1b[0m"
#define COLOR_BOLD    "\x1b[1m"
#define COLOR_RED     "\x1b[31m"   /* Untuk Error / Padding / NULL */
#define COLOR_GREEN   "\x1b[32m"   /* Untuk Data Valid / Sukses    */
#define COLOR_YELLOW  "\x1b[33m"   /* Untuk Indeks / Info Penting  */
#define COLOR_BLUE    "\x1b[34m"
#define COLOR_MAGENTA "\x1b[35m"   /* Untuk Offset Memory (Hex)    */
#define COLOR_CYAN    "\x1b[36m"   /* Untuk Bingkai Tabel (Border) */
#define COLOR_GRAY    "\x1b[90m"   /* Untuk Area Kosong (Unused)   */


/* =========================================================
 *  TIPE DATA UTAMA
 * ========================================================= */

/*
 * Semua "pointer" di dalam arena direpresentasikan sebagai
 * offset (ptrdiff_t) relatif terhadap awal buffer.
 * Nilai ARENA_INVALID (-1) menyatakan "NULL pointer".
 */
typedef ptrdiff_t arena_offset_t;

/*
 * Struktur Arena Allocator.
 * Seluruh manajemen memori dilakukan melalui struktur ini.
 * Tidak boleh diakses langsung dari luar — gunakan API.
 */
typedef struct {
    uint8_t  *buffer;      /* blok memori mentah              */
    size_t    capacity;    /* ukuran total buffer (bytes)      */
    size_t    used;        /* byte yang sudah terpakai         */
    size_t    alloc_count; /* jumlah alokasi yang berhasil     */
} Arena;

/* =========================================================
 *  DEKLARASI FUNGSI API 
 * ========================================================= */

/**
 * arena_create  — alokasikan buffer eksternal dan inisialisasi arena.
 *
 * @param capacity  ukuran arena dalam bytes.
 * @return          pointer ke Arena yang siap digunakan,
 *                  atau NULL bila gagal.
 *
 * Catatan: Satu-satunya fungsi yang memanggil malloc secara sah
 *          (pada level infrastruktur, BUKAN level struktur data).
 */
Arena *arena_create(size_t capacity);

/**
 * arena_init  — inisialisasi arena menggunakan buffer yang sudah ada.
 *
 * @param arena     pointer ke objek Arena yang akan diinisialisasi.
 * @param buffer    buffer memori yang disediakan pemanggil.
 * @param capacity  ukuran buffer dalam bytes.
 *
 * Berguna bila buffer berasal dari stack, file mapping, dsb.
 */
void arena_init(Arena *arena, uint8_t *buffer, size_t capacity);

/**
 * arena_alloc  — alokasikan blok memori di dalam arena.
 *
 * @param arena  arena yang digunakan.
 * @param size   ukuran blok yang diminta (bytes).
 * @return       offset ke blok yang dialokasikan,
 *               atau ARENA_INVALID bila arena penuh / size == 0.
 *
 * Blok dikembalikan dengan alignment ARENA_ALIGNMENT.
 * Memori di-zero-kan setelah alokasi.
 */
arena_offset_t arena_alloc(Arena *arena, size_t size);

/**
 * arena_get  — ubah offset menjadi pointer yang dapat digunakan.
 *
 * @param arena   arena sumber.
 * @param offset  offset yang diperoleh dari arena_alloc.
 * @return        pointer ke data, atau NULL bila offset tidak valid.
 */
void *arena_get(const Arena *arena, arena_offset_t offset);

/**
 * arena_reset  — bebaskan seluruh alokasi sekaligus (O(1)).
 *
 * Tidak ada data yang dihapus secara fisik; hanya penanda 'used'
 * yang direset ke nol. Semua offset sebelumnya menjadi tidak valid.
 *
 * @param arena  arena yang akan direset.
 */
void arena_reset(Arena *arena);

/**
 * arena_destroy  — bebaskan buffer yang dibuat oleh arena_create.
 *
 * Hanya dipanggil bila arena dibuat melalui arena_create.
 * Setelah dipanggil, pointer arena tidak boleh digunakan lagi.
 *
 * @param arena  arena yang akan dihancurkan.
 */
void arena_destroy(Arena *arena);

/* =========================================================
 *  UTILITAS & DIAGNOSTIK
 * ========================================================= */

/**
 * arena_dump  — tampilkan kondisi arena dalam format ASCII grid 2D.
 *
 * @param arena       arena yang divisualisasikan.
 * @param bytes_per_row  jumlah byte per baris pada grid (0 = default 16).
 * @param limit_bytes batas maksimal byte yang ditampilkan (0 = tampilkan semua).
 */
void arena_dump(const Arena *arena, size_t bytes_per_row, size_t limit_bytes, size_t jumlah_mhs);

/**
 * arena_stats  — tampilkan statistik efisiensi arena.
 */
void arena_stats(const Arena *arena);

/**
 * arena_remaining  — jumlah byte yang masih tersedia.
 */
size_t arena_remaining(const Arena *arena);

/**
 * arena_usage_percent  — persentase kapasitas yang sudah terpakai.
 */
double arena_usage_percent(const Arena *arena);

#endif /* ARENA_H */
