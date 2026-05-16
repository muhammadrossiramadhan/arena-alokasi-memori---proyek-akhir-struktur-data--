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
 * HELPER PRESENTASI DOSEN
 * ========================================================= */
static void pause_presentation(void) {
    printf("\n[Tekan ENTER untuk Lanjut ke Sesi Berikutnya...]");
    /* Membersihkan sisa karakter/newline dari input (scanf) sebelumnya */
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
    /* Menunggu dosen/user menekan Enter */
    getchar();

    /* Clear Screen Cross-Platform */
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* =========================================================
 * FUNGSI VISUALISASI & PEMROSESAN DOSEN
 * ========================================================= */

void array_visualize(Arena *arena, ArenaArray *arr)
{
    printf("\n");
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                 DYNAMIC ARRAY VISUALIZATION                " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);

    size_t len = arena_array_length(arena, arr);
    ArenaArrayHeader *hdr = (ArenaArrayHeader *)arena_get(arena, arr->header_offset);

    printf(COLOR_CYAN "│" COLOR_RESET "  Offset Header : " COLOR_MAGENTA "0x%04tX                                     " COLOR_CYAN "│\n" COLOR_RESET, arr->header_offset);
    printf(COLOR_CYAN "│" COLOR_RESET "  Offset Data   : " COLOR_MAGENTA "0x%04tX                                     " COLOR_CYAN "│\n" COLOR_RESET, hdr->data_offset);
    printf(COLOR_CYAN "│" COLOR_RESET "  Kapasitas     : " COLOR_YELLOW "%-42zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, hdr->capacity);
    printf(COLOR_CYAN "│" COLOR_RESET "  Terisi        : " COLOR_GREEN "%-42zu" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, len);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD COLOR_GREEN "                      [ MEMORY KONTIGU ]                    " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);

    for (size_t i = 0; i < len; i++) {
        Mahasiswa *m = (Mahasiswa *)arena_array_get(arena, arr, i);
        if (m) {
            arena_offset_t elem_off = hdr->data_offset + (i * hdr->elem_size);
            printf(COLOR_CYAN "  | " COLOR_YELLOW "[Idx: %02zu]" COLOR_CYAN " | Off: " COLOR_MAGENTA "0x%04tX" COLOR_CYAN " | " COLOR_GREEN "%-20s" COLOR_CYAN " | IPK: " COLOR_YELLOW "%.2f" COLOR_CYAN " |\n" COLOR_RESET, i, elem_off, m->nama, m->ipk);
        }
        if (i < len - 1) {
            printf(COLOR_CYAN "  ├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
        }
    }
    printf(COLOR_CYAN "  ╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
}

void list_visualize(Arena *arena, ArenaList *list)
{
    printf("\n");
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                 LINKED LIST VISUALIZATION                  " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "  Offset Head : " COLOR_MAGENTA "0x%04tX                                     " COLOR_CYAN "│\n" COLOR_RESET, list->head_offset);
    printf(COLOR_CYAN "│" COLOR_RESET "  Offset Tail : " COLOR_MAGENTA "0x%04tX                                     " COLOR_CYAN "│\n" COLOR_RESET, list->tail_offset);
    printf(COLOR_CYAN "│" COLOR_RESET "  Panjang     : " COLOR_GREEN "%-37zu" COLOR_RESET " node " COLOR_CYAN "│\n" COLOR_RESET, list->length);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);

    arena_offset_t cur = list->head_offset;
    size_t idx = 0;

    printf(COLOR_BOLD COLOR_GREEN "             [ HEAD ]\n" COLOR_RESET);
    printf(COLOR_GREEN "                 |\n" COLOR_RESET);
    printf(COLOR_GREEN "                 v\n" COLOR_RESET);

    while (cur != ARENA_INVALID) {
        ArenaListNode *node = (ArenaListNode *)arena_get(arena, cur);
        MataKuliah *mk = (MataKuliah *)(node + 1);

        printf(COLOR_CYAN "  ╭────────────────────────────────────╮\n" COLOR_RESET);
        printf(COLOR_CYAN "  | " COLOR_YELLOW "Node [%02zu]" COLOR_CYAN "                          |\n" COLOR_RESET, idx);
        printf(COLOR_CYAN "  | " COLOR_RESET "Offset : " COLOR_MAGENTA "0x%04tX" COLOR_CYAN "                   |\n" COLOR_RESET, cur);
        printf(COLOR_CYAN "  | " COLOR_RESET "Kode   : " COLOR_GREEN "%-8s" COLOR_CYAN "                  |\n" COLOR_RESET, mk->kode);
        printf(COLOR_CYAN "  | " COLOR_RESET "SKS    : " COLOR_YELLOW "%-4d" COLOR_CYAN "                      |\n" COLOR_RESET, mk->sks);
        printf(COLOR_CYAN "  | " COLOR_RESET "Nilai  : " COLOR_YELLOW "%-4.1f" COLOR_CYAN "                      |\n" COLOR_RESET, mk->nilai);
        
        if (node->next != ARENA_INVALID) {
            printf(COLOR_CYAN "  | " COLOR_RESET "Next   : " COLOR_MAGENTA "0x%04tX" COLOR_CYAN "                   |\n" COLOR_RESET, node->next);
            printf(COLOR_CYAN "  ╰────────────────────────────────────╯\n" COLOR_RESET);
            printf(COLOR_GREEN "                 |\n" COLOR_RESET);
            printf(COLOR_GREEN "                 v\n" COLOR_RESET);
        } else {
            printf(COLOR_CYAN "  | " COLOR_RESET "Next   : " COLOR_RED "NULL" COLOR_CYAN "                     |\n" COLOR_RESET);
            printf(COLOR_CYAN "  ╰────────────────────────────────────╯\n" COLOR_RESET);
            printf(COLOR_RED "                 |\n" COLOR_RESET);
            printf(COLOR_BOLD COLOR_RED "              [ NULL ]\n" COLOR_RESET);
        }

        cur = node->next;
        idx++;
    }
}

void stack_visualize(Arena *arena, ArenaStack *stack)
{
    printf("\n");
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                    STACK VISUALIZATION                     " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);

    size_t top = arena_stack_get_top(arena, stack);
    ArenaStackHeader *hdr = (ArenaStackHeader *)arena_get(arena, stack->header_offset);

    printf(COLOR_BOLD COLOR_MAGENTA "                 [ TOP OF STACK ]\n" COLOR_RESET);
    printf(COLOR_MAGENTA "                        |\n" COLOR_RESET);
    printf(COLOR_MAGENTA "                        v\n" COLOR_RESET);
    printf(COLOR_CYAN "  .---------------------------------------------------------------.\n" COLOR_RESET);
    printf(COLOR_CYAN "  .------------------------------------------------------------.\n" COLOR_RESET);

    if (top == 0 || !hdr) {
        printf(COLOR_CYAN "  |" COLOR_RED "                           (KOSONG)                            " COLOR_CYAN "|\n" COLOR_RESET);
        printf(COLOR_CYAN "  |" COLOR_RED "                        (KOSONG)                            " COLOR_CYAN "|\n" COLOR_RESET);
    } else {
        for (int i = (int)top - 1; i >= 0; i--) {
            Mahasiswa *m = (Mahasiswa *)arena_stack_get(arena, stack, (size_t)i);
            if (m) {
                arena_offset_t elem_off = hdr->data_offset + (i * hdr->elem_size);
                printf(COLOR_CYAN "  | " COLOR_YELLOW "[Idx: %02d]" COLOR_CYAN " | Off: " COLOR_MAGENTA "0x%04tX" COLOR_CYAN " | " COLOR_GREEN "%-20s" COLOR_CYAN " | IPK: " COLOR_YELLOW "%.2f" COLOR_CYAN " |\n" COLOR_RESET, i, elem_off, m->nama, m->ipk);
            }
            if (i > 0) printf(COLOR_CYAN "  |---------------------------------------------------------------|\n" COLOR_RESET);
            if (i > 0) printf(COLOR_CYAN "  |------------------------------------------------------------|\n" COLOR_RESET);
        }
    }
    printf(COLOR_CYAN "  '---------------------------------------------------------------'\n" COLOR_RESET);
    printf(COLOR_CYAN "  '------------------------------------------------------------'\n" COLOR_RESET);
    printf(COLOR_MAGENTA "                        |\n" COLOR_RESET);
    printf(COLOR_BOLD COLOR_MAGENTA "                   [ BOTTOM ]\n" COLOR_RESET);
}

void process_batch(Arena *arena, ArenaStack *stack, int batch_size)
{
    int batch = 1;
    printf("\n");
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                     BATCH PROCESSING                       " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET " Data diambil dari tumpukan (LIFO) sesuai Batch Size,       " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET " lalu dieksekusi bersamaan dalam 1 siklus processing.       " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET " Batch Size : " COLOR_YELLOW "%-46d" COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET, batch_size);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);

    clock_t total_start = clock();

    while (!arena_stack_is_empty(arena, stack)) {
        size_t top_now = arena_stack_get_top(arena, stack);
        int items_to_pop = (top_now < (size_t)batch_size) ? (int)top_now : batch_size;

        printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
        printf(COLOR_CYAN "│" COLOR_BOLD " BATCH %-2d" COLOR_RESET " (Memproses %-2d data)                             " COLOR_CYAN "│\n" COLOR_RESET, batch++, items_to_pop);
        printf(COLOR_CYAN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);

        printf(COLOR_CYAN "│" COLOR_YELLOW " 1. Mengumpulkan data dari Top Stack (LIFO)...              " COLOR_CYAN "│\n" COLOR_RESET);
        for (int i = 0; i < items_to_pop; i++) {
            Mahasiswa temp;
            arena_stack_pop(arena, stack, &temp);
            printf(COLOR_CYAN "│" COLOR_RESET " [Pop] " COLOR_MAGENTA "-> " COLOR_GREEN "%-44s" COLOR_CYAN "│\n" COLOR_RESET, temp.nama);
            printf(COLOR_CYAN "│" COLOR_RESET "    - " COLOR_GREEN "%-54s" COLOR_CYAN "│\n" COLOR_RESET, temp.nama);
        }
        
        printf(COLOR_CYAN "│" COLOR_RESET "                                                            " COLOR_CYAN "│\n" COLOR_RESET);
        
        /* --- Simulasi Delay (Btop-Style Braille Meter) --- */
        printf(COLOR_CYAN "│" COLOR_YELLOW " 2. Eksekusi Paralel dalam 1 siklus waktu...                " COLOR_CYAN "│\n" COLOR_RESET);
        printf(COLOR_CYAN "│" COLOR_RESET "    CPU Load [" COLOR_BOLD COLOR_GREEN);
        fflush(stdout); /* Paksa buffer mencetak teks sebelum ada newline (\n) */
        for (int p = 0; p < 20; p++) {
            clock_t start = clock();
            /* Tunggu sekitar 0.04 detik per blok (Total ~0.8 detik) */
            while (clock() < start + (CLOCKS_PER_SEC * 4 / 100)) { } 
            printf("⣿"); /* Karakter Braille padat ala btop */
            fflush(stdout);
        }
        printf(COLOR_RESET COLOR_CYAN "]" COLOR_GREEN " 100%% SELESAI" COLOR_RESET "          " COLOR_CYAN "│\n" COLOR_RESET);
        printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    }

    clock_t total_end = clock();
    double total_time = ((double)(total_end - total_start)) / CLOCKS_PER_SEC;

    printf(COLOR_GREEN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_BOLD " Total Waktu Pemrosesan : " COLOR_YELLOW "%-27.4f" COLOR_RESET " detik " COLOR_GREEN "│\n" COLOR_RESET, total_time);
    printf(COLOR_GREEN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
}

/* =========================================================
 * FUNGSI UTAMA
 * ========================================================= */

int main(void)
{
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "             PENUGASAN AKHIR STRUKTUR DATA 2026             " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET "      Implementasi Struktur Data Berbasis Arena Allocator   " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);

    /* --- 1. INPUT KAPASITAS ARENA --- */
    size_t arena_capacity;
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                   [ARENA INITIALIZATION]                   " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    printf("Rekomendasi Arena:\n");
    printf("1. Small  : 1024 bytes\n");
    printf("2. Medium : 4096 bytes\n");
    printf("3. Large  : 8192 bytes\n\n");
    printf("Masukkan kapasitas arena (byte): ");
    if (scanf("%zu", &arena_capacity) != 1 || arena_capacity <= 0) {
        printf("ERROR: Kapasitas arena tidak valid.\n");
        return 1;
    }

    /* --- 2. ARENA DIBUAT --- */
    Arena *arena = arena_create(arena_capacity);
    if (!arena) return 1;

    printf("\n");
    printf(COLOR_CYAN "╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                 [MINGGU 1] ARENA ALLOCATOR                 " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    printf("Arena berhasil dibuat.\n\n");
    printf("Kapasitas Arena : %zu byte\n", arena->capacity);
    printf("Offset Awal     : %zu byte\n", arena->used);
    printf("Alignment       : %d byte\n", ARENA_ALIGNMENT);

    /* --- 3. ARENA KOSONG DITAMPILKAN --- */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                  [ARENA MEMORY DUMP AWAL]                  " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
    
    int pilihan_dump = 1;
    printf("Opsi Visualisasi Memory Dump:\n");
    printf("1. Pendek (256 byte - Fokus & Mudah Dibaca)\n");
    printf("2. Penuh  (Seluruh Kapasitas Arena - Bukti Alokasi)\n");
    printf("Masukkan pilihan (1/2): ");
    if (scanf("%d", &pilihan_dump) != 1 || (pilihan_dump != 1 && pilihan_dump != 2)) {
        pilihan_dump = 1; /* Default ke pendek jika input iseng/salah */
    }
    
    size_t dump_limit = (pilihan_dump == 2) ? 0 : 256;
    arena_dump(arena, 16, dump_limit);

    if (dump_limit > 0 && arena->capacity > dump_limit) {
        printf(COLOR_YELLOW "\n[INFO] Dump dibatasi untuk kemudahan membaca. "
               "Kapasitas penuh (%zu byte) akan diuji pada sesi Eksperimen Near Capacity.\n"
               COLOR_RESET, arena->capacity);
    }

    /* Jeda sebelum masuk ke Input Data */
    pause_presentation();

    /* --- 4. INPUT JUMLAH MAHASISWA & ARRAY DIBUAT --- */
    int jumlah_mahasiswa;
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                   [INPUT DATA MAHASISWA]                   " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    printf("Ukuran Struct Mahasiswa : %zu byte\n", sizeof(Mahasiswa));
    
    /* Estimasi aman: Setiap data akan masuk Array dan disalin ke Stack (dikali 2).
       Dikurangi 256 untuk overhead/metadata header struktur data. */
    size_t estimasi_aman = 0;
    if (arena->capacity > arena->used + 256) {
        estimasi_aman = (arena->capacity - arena->used - 256) / (sizeof(Mahasiswa) * 2);
    }
    
    printf("Estimasi Aman           : ±%zu mahasiswa\n\n", estimasi_aman);
    
    printf("Masukkan jumlah mahasiswa: ");
    if (scanf("%d", &jumlah_mahasiswa) != 1 || jumlah_mahasiswa <= 0) {
        printf("\n[PERINGATAN] Input tidak valid.\n");
        printf("=> Menggunakan sample default 3 mahasiswa...\n");
        jumlah_mahasiswa = 3;
    } else if ((size_t)jumlah_mahasiswa > estimasi_aman) {
        printf("\n[PERINGATAN] Jumlah mahasiswa terlalu besar untuk kapasitas arena!\n");
        printf("Rekomendasi maksimal: %zu mahasiswa.\n", estimasi_aman);
        printf("=> Menggunakan sample default 3 mahasiswa agar simulasi tetap berjalan...\n");
        jumlah_mahasiswa = 3;
    }

    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                  [MINGGU 2] DYNAMIC ARRAY                  " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);

    ArenaArray arr_mhs = arena_array_create(arena, (size_t)jumlah_mahasiswa, sizeof(Mahasiswa));
    
    /* Generate data otomatis agar user tidak pegal mengetik manual jika N besar */
    for (int i = 0; i < jumlah_mahasiswa; i++) {
        Mahasiswa mhs_dummy;
        mhs_dummy.id = 2026000 + i + 1;
        mhs_dummy.ipk = 3.50f + (0.01f * (i % 50)); // dummy IPK
        /* Gunakan snprintf agar aman dari buffer overflow (menghilangkan warning) */
        snprintf(mhs_dummy.nama, sizeof(mhs_dummy.nama), "Mhs %d", i + 1);
        
        if (arena_array_push(arena, &arr_mhs, &mhs_dummy) != 0) {
            printf("\n[SIMULASI OOM]\n");
            printf("Arena tidak cukup menampung mahasiswa ke-%d.\n", i + 1);
            printf("Solusi: Kurangi jumlah data atau gunakan arena berkapasitas lebih besar.\n");
            break; // Stop jika memori arena sudah mentok
        }
    }

    printf("\nJumlah Mahasiswa : %zu\n", arena_array_length(arena, &arr_mhs));
    printf("Kapasitas Array  : %d\n", jumlah_mahasiswa);
    printf("Ukuran Struct    : %zu byte\n\n", sizeof(Mahasiswa));
    /* Panggil visualisasi block kontigu (bergaya Stack namun Array) */
    array_visualize(arena, &arr_mhs);

    /* --- 5. LINKED LIST DIBUAT --- */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                   [MINGGU 2] LINKED LIST                   " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);

    ArenaList list_mk;
    arena_list_init(&list_mk, sizeof(MataKuliah));
    MataKuliah mk_data[] = {{"SD2026", 3, 85.0f}, {"ALG101", 3, 90.5f}};
    for (int i = 0; i < 2; i++) {
        arena_list_push_back(arena, &list_mk, &mk_data[i]);
    }
    
    printf("\nTraversal Linked List:\n\n");
    printf("[INFO] Nilai Offset menunjukkan posisi byte absolut data di dalam blok Arena.\n\n");
    /* Panggil visualisasi rantai node */
    list_visualize(arena, &list_mk);

    /* Jeda sebelum mendemokan Stack & Batch Processing */
    pause_presentation();

    /* --- 6. STACK DIBUAT --- */
    size_t data_terisi = arena_array_length(arena, &arr_mhs);
    ArenaStack tumpukan_berkas = arena_stack_create(arena, data_terisi, sizeof(Mahasiswa));

    /* --- 7. PUSH MAHASISWA KE STACK --- */
    for (size_t i = 0; i < data_terisi; i++) {
        Mahasiswa *mhs_aktif = (Mahasiswa *)arena_array_get(arena, &arr_mhs, i);
        if (mhs_aktif) {
            arena_stack_push(arena, &tumpukan_berkas, mhs_aktif);
        }
    }

    /* --- 8. VISUALISASI STACK --- */
    stack_visualize(arena, &tumpukan_berkas);

    /* --- 9. INPUT BATCH SIZE & BATCH PROCESSING --- */
    int batch_size;
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                  [BATCH PROCESSING CONFIG]                 " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    printf("Rekomendasi batch size: 2 - 5\n\n");
    printf("Masukkan batch size: ");
    if (scanf("%d", &batch_size) != 1 || batch_size <= 0) {
        printf("ERROR: Batch size tidak valid.\n");
        return 1;
    }
    
    process_batch(arena, &tumpukan_berkas, batch_size);

    /* --- 10. STATISTIK ARENA --- */
    arena_stats(arena);
    printf("\nEstimasi Mahasiswa Tambahan:\n");
    printf("Masih bisa menampung ±%zu mahasiswa.\n", arena_remaining(arena) / sizeof(Mahasiswa));

    /* Tampilan Memory Terakhir Sebelum Dibuat Penuh */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                    [ARENA MEMORY DUMP]                     " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
    
    arena_dump(arena, 16, dump_limit);
    if (dump_limit > 0) {
        printf(COLOR_YELLOW "\n[INFO] Dump dibatasi untuk kemudahan membaca. "
               "Kapasitas penuh (%zu byte) akan diuji pada sesi Eksperimen Near Capacity.\n"
               COLOR_RESET, arena->capacity);
    }

    /* Jeda sebelum masuk ke tahap Eksperimen (Minggu 4) */
    pause_presentation();

    /* --- 11. SIMULASI NEAR CAPACITY --- */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                 [EKSPERIMEN] NEAR CAPACITY                 " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    printf("Arena saat ini hampir penuh.\n\n");

    /* Manipulasi untuk membuat sisa persis 80 byte */
    size_t sisa_saat_ini = arena_remaining(arena);
    if (sisa_saat_ini > 80) {
        arena_alloc(arena, sisa_saat_ini - 80);
    }

    printf("Current Offset : %zu byte\n", arena->used);
    printf("Remaining      : %zu byte\n\n", arena_remaining(arena));
    printf("Mencoba alloc 128 byte...\n\n");
    
    arena_offset_t oom_off = arena_alloc(arena, 128);
    if (oom_off == ARENA_INVALID) {
        printf("\nERROR:\nArena Out Of Memory\n");
    }

    /* --- 12. COMPARE MALLOC VS ARENA --- */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                [EKSPERIMEN] MALLOC VS ARENA                " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);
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
    (void)sum_malloc; /* Menghilangkan warning unused variable tanpa perlu di-printf */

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
    (void)sum_arena; /* Menghilangkan warning unused variable tanpa perlu di-printf */

    start = clock();
    arena_reset(bench_arena);
    end = clock();
    t_arena_reset = ((double)(end - start)) / CLOCKS_PER_SEC;
    arena_destroy(bench_arena);

    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                HASIL KOMPARASI (DETIK)                     " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────┬──────────────────┬────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD " Operasi            " COLOR_CYAN "│" COLOR_BOLD " Malloc & Free    " COLOR_CYAN "│" COLOR_BOLD " Arena Allocator    " COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "├────────────────────┼──────────────────┼────────────────────┤\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_RESET " Alokasi            " COLOR_CYAN "│" COLOR_YELLOW " %10.4f s     " COLOR_CYAN "│" COLOR_GREEN " %10.4f s       " COLOR_CYAN "│\n" COLOR_RESET, t_malloc_alloc, t_arena_alloc);
    printf(COLOR_CYAN "│" COLOR_RESET " Traversal(Cache)   " COLOR_CYAN "│" COLOR_YELLOW " %10.4f s     " COLOR_CYAN "│" COLOR_GREEN " %10.4f s       " COLOR_CYAN "│\n" COLOR_RESET, t_malloc_trav, t_arena_trav);
    printf(COLOR_CYAN "│" COLOR_RESET " Pembebasan/Reset   " COLOR_CYAN "│" COLOR_YELLOW " %10.4f s     " COLOR_CYAN "│" COLOR_GREEN " %10.4f s       " COLOR_CYAN "│\n" COLOR_RESET, t_malloc_free, t_arena_reset);
    printf(COLOR_CYAN "╰────────────────────┴──────────────────┴────────────────────╯\n" COLOR_RESET);

    printf(COLOR_GREEN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_BOLD "                ANALISIS CACHE LOCALITY                     " COLOR_RESET COLOR_GREEN "│\n" COLOR_RESET);
    printf(COLOR_GREEN "├────────────────────────────────────────────────────────────┤\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_RESET " Arena Allocator lebih cepat saat Traversal karena data     " COLOR_GREEN "│\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_RESET " tersimpan berdekatan (Contiguous Memory). Hal ini          " COLOR_GREEN "│\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_RESET " meminimalkan Cache Miss pada CPU dibandingkan malloc()     " COLOR_GREEN "│\n" COLOR_RESET);
    printf(COLOR_GREEN "│" COLOR_RESET " yang datanya terfragmentasi secara acak di Heap.           " COLOR_GREEN "│\n" COLOR_RESET);
    printf(COLOR_GREEN "╰────────────────────────────────────────────────────────────╯\n" COLOR_RESET);

    /* --- 13. ARENA RESET --- */
    printf(COLOR_CYAN "\n╭────────────────────────────────────────────────────────────╮\n" COLOR_RESET);
    printf(COLOR_CYAN "│" COLOR_BOLD "                       [ARENA RESET]                        " COLOR_RESET COLOR_CYAN "│\n" COLOR_RESET);
    printf(COLOR_CYAN "╰────────────────────────────────────────────────────────────╯\n\n" COLOR_RESET);
    size_t offset_sebelum = arena->used;
    arena_reset(arena);
    printf("\nOffset Sebelum Reset : %zu\n", offset_sebelum);
    printf("Offset Sesudah Reset : %zu\n\n", arena->used);
    printf("Reset arena berhasil.\n");

    /* --- 14. ARENA FREE --- */
    arena_destroy(arena);
    return 0;
}