#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "rlutil.h"

#define NAMA_FILE "inventory.txt"
#define JUMLAH_KELOMPOK 5
#define MAX_ITEM 150
#define MAX_KELOMPOK 30
#define MAX_NAMA 60
#define MAX_DESKRIPSI 150

const char *DAFTAR_KELOMPOK[JUMLAH_KELOMPOK] = {
    "Semen", "Cat", "Keramik", "Sanitasi", "Elektronik"
};

typedef struct {
    char kelompok[MAX_KELOMPOK];
    char nama[MAX_NAMA];
    char deskripsi[MAX_DESKRIPSI];
    long long harga;
} Item;

void buangsisa(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

void hapusenter(char *teks) {
    teks[strcspn(teks, "\r\n")] = '\0';
}

void rapispasi(char *teks) {
    size_t awal = 0;
    size_t akhir = strlen(teks);
    while (teks[awal] != '\0' && isspace((unsigned char)teks[awal])) {
        awal++;
    }
    while (akhir > awal && isspace((unsigned char)teks[akhir - 1])) {
        akhir--;
    }
    if (awal > 0 && akhir > awal) {
        memmove(teks, teks + awal, akhir - awal);
    }
    teks[akhir - awal] = '\0';
}

void bersihkanpenuh(void) {
    printf("\033[2J\033[3J\033[H");
    fflush(stdout);
}

void buatheader(const char *judul) {
    bersihkanpenuh();
    printf("============================================================\n");
    printf("  %s\n", judul);
    printf("============================================================\n\n");
}

void jedatulisan(const char *pesan) {
    printf("\n%s", pesan);
    fflush(stdout);
    getkey();
    printf("\n");
}

void infokembali(const char *pesan) {
    printf("\n%s\n", pesan);
    jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
}

int konfirmasi(const char *pesan) {
    printf("%s", pesan);
    fflush(stdout);
    hidecursor();
    while (1) {
        int tombol = getkey();
        if (tombol >= 32 && tombol <= 126) {
            int huruf = tolower(tombol);
            if (huruf == 'y' || huruf == 'n') {
                printf("%c\n", toupper(huruf));
                showcursor();
                return (huruf == 'y');
            }
        }
    }
}

int samateks(const char *a, const char *b) {
    size_t i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

int carikelompok(const char *nama) {
    for (int i = 0; i < JUMLAH_KELOMPOK; i++) {
        if (samateks(nama, DAFTAR_KELOMPOK[i])) {
            return i;
        }
    }
    return -1;
}

int parseharga(const char *teks, long long *hasil) {
    if (teks[0] == '\0' || strlen(teks) > 15) {
        return 0;
    }
    for (int i = 0; teks[i] != '\0'; i++) {
        if (!isdigit((unsigned char)teks[i])) {
            return 0;
        }
    }
    long long nilai = strtoll(teks, NULL, 10);
    if (nilai <= 0) {
        return 0;
    }
    *hasil = nilai;
    return 1;
}

int bacateks(const char *pesan, char *tujuan, int ukuran, int wajibisi) {
    showcursor();
    while (1) {
        printf("%s", pesan);
        fflush(stdout);
        if (fgets(tujuan, ukuran, stdin) == NULL) {
            return 0;
        }
        if (strchr(tujuan, '\n') == NULL) {
            int sisa = getchar();
            if (sisa != '\n' && sisa != EOF) {
                buangsisa();
                printf("  Input terlalu panjang. Maksimal %d karakter.\n", ukuran - 1);
                continue;
            }
        }
        hapusenter(tujuan);
        rapispasi(tujuan);
        if (wajibisi && tujuan[0] == '\0') {
            printf("  Input tidak boleh kosong. Silakan isi kembali.\n");
            continue;
        }
        if (strchr(tujuan, '|') != NULL) {
            printf("  Karakter '|' tidak diperbolehkan.\n");
            continue;
        }
        return 1;
    }
}

int bacaharga(const char *pesan, long long *hasil, int wajibisi) {
    char cadangan[21];
    while (1) {
        if (!bacateks(pesan, cadangan, (int)sizeof(cadangan), wajibisi)) {
            return 0;
        }
        if (cadangan[0] == '\0') {
            return 2;
        }
        if (parseharga(cadangan, hasil)) {
            return 1;
        }
        printf("  Masukkan angka bulat positif tanpa titik/koma/huruf (maks 15 digit).\n");
    }
}

void rupiah(long long harga, char *hasil, size_t ukuran) {
    char mentah[21];
    snprintf(mentah, sizeof(mentah), "%lld", harga);
    int len = (int)strlen(mentah);
    size_t p = (size_t)snprintf(hasil, ukuran, "Rp ");

    for (int i = 0; i < len && p < ukuran - 1; i++) {
        if (i > 0 && (len - i) % 3 == 0) {
            hasil[p++] = '.';
        }
        if (p < ukuran - 1) {
            hasil[p++] = mentah[i];
        }
    }
    hasil[p] = '\0';
}

int simpandata(const Item daftar[], int jumlah) {
    FILE *file = fopen(NAMA_FILE, "w");
    if (file == NULL) {
        printf("  Gagal membuka file %s untuk menyimpan data.\n", NAMA_FILE);
        return 0;
    }
    for (int i = 0; i < jumlah; i++) {
        fprintf(file, "%s|%s|%s|%lld\n",
                daftar[i].kelompok, daftar[i].nama,
                daftar[i].deskripsi, daftar[i].harga);
    }
    fclose(file);
    return 1;
}

int muatdata(Item daftar[], int maxitem) {
    FILE *file = fopen(NAMA_FILE, "r");
    char baris[500];
    int jumlah = 0;

    if (file == NULL) {
        return 0;
    }
    while (jumlah < maxitem && fgets(baris, (int)sizeof(baris), file) != NULL) {
        hapusenter(baris);
        rapispasi(baris);
        if (baris[0] == '\0') {
            continue;
        }

        char *p1 = strchr(baris, '|');
        char *p2 = (p1 != NULL) ? strchr(p1 + 1, '|') : NULL;
        char *p3 = (p2 != NULL) ? strchr(p2 + 1, '|') : NULL;
        if (p1 == NULL || p2 == NULL || p3 == NULL || strchr(p3 + 1, '|') != NULL) {
            continue;
        }
        *p1 = '\0';
        *p2 = '\0';
        *p3 = '\0';

        char *fkel = baris, *fnama = p1 + 1, *fdesk = p2 + 1, *fharga = p3 + 1;
        rapispasi(fkel);
        rapispasi(fnama);
        rapispasi(fdesk);
        rapispasi(fharga);

        int idkel = carikelompok(fkel);
        long long hargaval;
        if (idkel == -1 ||
            fnama[0] == '\0' || strlen(fnama) >= MAX_NAMA ||
            fdesk[0] == '\0' || strlen(fdesk) >= MAX_DESKRIPSI ||
            !parseharga(fharga, &hargaval)) {
            continue;
        }

        strcpy(daftar[jumlah].kelompok, DAFTAR_KELOMPOK[idkel]);
        strcpy(daftar[jumlah].nama, fnama);
        strcpy(daftar[jumlah].deskripsi, fdesk);
        daftar[jumlah].harga = hargaval;
        jumlah++;
    }
    fclose(file);
    return jumlah;
}

void cetakdeskripsi(const char *teks, int lebarmaks) {
    const char *desk = "     Deskripsi : ";
    int panjangdesk = (int)strlen(desk);
    size_t panjang = strlen(teks);
    size_t posisi = 0;

    while (posisi < panjang) {
        size_t sisa = panjang - posisi;
        size_t ambil = sisa;
        size_t lanjut = panjang;

        if (sisa > (size_t)lebarmaks) {
            size_t spasi = posisi + (size_t)lebarmaks;
            while (spasi > posisi && !isspace((unsigned char)teks[spasi])) {
                spasi--;
            }
            if (spasi > posisi) {
                ambil = spasi - posisi;
                lanjut = spasi + 1;
                while (lanjut < panjang && isspace((unsigned char)teks[lanjut])) {
                    lanjut++;
                }
            } else {
                ambil = (size_t)lebarmaks;
                lanjut = posisi + (size_t)lebarmaks;
            }
        }

        printf("%*s%.*s\n", posisi == 0 ? 0 : panjangdesk,
               posisi == 0 ? desk : "", (int)ambil, teks + posisi);
        posisi = lanjut;
    }
}

void cetakitemdetail(const Item *item) {
    char hargateks[40];
    rupiah(item->harga, hargateks, sizeof(hargateks));
    printf("     Kelompok  : %s\n", item->kelompok);
    printf("     Nama      : %s\n", item->nama);
    printf("     Harga     : %s\n", hargateks);
    cetakdeskripsi(item->deskripsi, 43);
}

void cetakblokitem(const char *label, const Item *item) {
    printf("%s\n", label);
    printf("------------------------------------------------------------\n");
    cetakitemdetail(item);
    printf("------------------------------------------------------------\n\n");
}

int kumpulkankelompok(const Item daftar[], int jumlah, const char *kelompok, int indeks[]) {
    int banyak = 0;
    for (int i = 0; i < jumlah; i++) {
        if (samateks(daftar[i].kelompok, kelompok)) {
            indeks[banyak++] = i;
        }
    }
    return banyak;
}

int cariduplikat(const Item daftar[], int jumlah, const char *kelompok, const char *nama, int kecualikan) {
    for (int i = 0; i < jumlah; i++) {
        if (i != kecualikan && samateks(daftar[i].kelompok, kelompok) && samateks(daftar[i].nama, nama)) {
            return i;
        }
    }
    return -1;
}

int konfirmasiduplikat(const Item daftar[], int jumlah, const char *kelompok, const char *nama, int kecualikan) {
    int iddup = cariduplikat(daftar, jumlah, kelompok, nama, kecualikan);
    if (iddup == -1) {
        return 1;
    }
    char hargadup[40];
    rupiah(daftar[iddup].harga, hargadup, sizeof(hargadup));
    printf("  Catatan: \"%s\" sudah ada di %s (%s).\n",
           daftar[iddup].nama, daftar[iddup].kelompok, hargadup);
    return konfirmasi("  Tetap gunakan nama ini? (Y/N): ");
}

int pilihopsi(const char *judul, const char *keterangan, const Item *detail,
              const char *opsi[], const char *info[], int jumlahopsi,
              const char *shortcut, int idbatal, const char *petunjuk) {
    int lebar = 18;
    int pilihan = 0;
    int perlugambar = 1;
    int hasil = -1;
    int batasshortcut = (idbatal >= 0) ? idbatal : jumlahopsi;

    for (int i = 0; i < jumlahopsi; i++) {
        int p = (int)strlen(opsi[i]);
        if (p > lebar) {
            lebar = p;
        }
    }

    hidecursor();
    while (hasil == -1) {
        if (perlugambar) {
            buatheader(judul);
            if (detail != NULL) {
                cetakblokitem("Data yang dipilih:", detail);
            }
            if (keterangan != NULL) {
                printf("%s\n", keterangan);
            }
            printf("------------------------------------------------------------\n");
            for (int i = 0; i < jumlahopsi; i++) {
                if (i == idbatal) {
                    printf("\n");
                }
                printf("  %-*s%s\n", lebar, opsi[i], (i == pilihan) ? " <" : "");
                if (info != NULL && info[i] != NULL) {
                    printf("      %s\n", info[i]);
                }
            }
            printf("------------------------------------------------------------\n");
            printf("Navigasi   : Panah Atas/Bawah + Enter\n");
            printf("Shortcut   : %s\n", petunjuk);
            fflush(stdout);
            perlugambar = 0;
        }

        int tombol = getkey();
        if (tombol == KEY_UP) {
            pilihan = (pilihan - 1 + jumlahopsi) % jumlahopsi;
            perlugambar = 1;
        } else if (tombol == KEY_DOWN) {
            pilihan = (pilihan + 1) % jumlahopsi;
            perlugambar = 1;
        } else if (tombol == KEY_ENTER || tombol == '\r' || tombol == '\n') {
            hasil = pilihan;
        } else if (tombol >= 32 && tombol <= 126) {
            int huruf = tolower(tombol);
            if (huruf == '0' && idbatal >= 0) {
                hasil = idbatal;
            } else {
                const char *pos = strchr(shortcut, huruf);
                if (pos != NULL && (int)(pos - shortcut) < batasshortcut) {
                    hasil = (int)(pos - shortcut);
                }
            }
        }
    }
    showcursor();
    return hasil;
}

int pilihkelompok(const char *judul, const char *keterangan) {
    const char *opsi[] = {
        "1. Semen", "2. Cat", "3. Keramik",
        "4. Sanitasi", "5. Elektronik", "0. Batal / Kembali"
    };
    int id = pilihopsi(judul, keterangan, NULL, opsi, NULL,
                       JUMLAH_KELOMPOK + 1, "12345", JUMLAH_KELOMPOK,
                       "Tekan 1-5 untuk memilih, atau 0 untuk batal");
    return (id == JUMLAH_KELOMPOK) ? -1 : id;
}

int pilihitem(const char *judul, const char *kelompok, const Item daftar[],
              const int indeks[], int banyak) {
    char teks[MAX_ITEM + 1][MAX_NAMA + 10];
    char hargabaris[MAX_ITEM + 1][40];
    const char *opsi[MAX_ITEM + 1];
    const char *info[MAX_ITEM + 1];
    char ket[60], hargateks[40];

    for (int i = 0; i < banyak; i++) {
        rupiah(daftar[indeks[i]].harga, hargateks, sizeof(hargateks));
        snprintf(teks[i], sizeof(teks[i]), "%2d. %s", i + 1, daftar[indeks[i]].nama);
        snprintf(hargabaris[i], sizeof(hargabaris[i]), "Harga : %s", hargateks);
        opsi[i] = teks[i];
        info[i] = hargabaris[i];
    }
    strcpy(teks[banyak], "0. Batal / Kembali");
    opsi[banyak] = teks[banyak];
    info[banyak] = NULL;

    snprintf(ket, sizeof(ket), "Kelompok : %s\nPilih barang:", kelompok);

    int id = pilihopsi(judul, ket, NULL, opsi, info, banyak + 1,
                       "", banyak, "Tekan 0 untuk batal");
    return (id == banyak) ? -1 : indeks[id];
}

int pilihitemdarikelompok(const char *judul, const char *ketkelompok,
                          const Item daftar[], int jumlah) {
    if (jumlah == 0) {
        buatheader(judul);
        infokembali("Inventory masih kosong.");
        return -1;
    }
    while (1) {
        int indeks[MAX_ITEM];
        int idkelompok = pilihkelompok(judul, ketkelompok);
        if (idkelompok == -1) {
            return -1;
        }
        int banyak = kumpulkankelompok(daftar, jumlah, DAFTAR_KELOMPOK[idkelompok], indeks);
        if (banyak == 0) {
            buatheader(judul);
            printf("Belum ada data pada kelompok %s.\n", DAFTAR_KELOMPOK[idkelompok]);
            jedatulisan("Tekan sembarang tombol untuk memilih kelompok lain...");
            continue;
        }
        int iditem = pilihitem(judul, DAFTAR_KELOMPOK[idkelompok], daftar, indeks, banyak);
        if (iditem != -1) {
            return iditem;
        }
    }
}

void tambahdata(Item daftar[], int *jumlah) {
    if (*jumlah >= MAX_ITEM) {
        buatheader("TAMBAH DATA BARANG");
        printf("Kapasitas inventori sudah penuh (%d / %d item).\n", *jumlah, MAX_ITEM);
        jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
        return;
    }

    int idkelompok = pilihkelompok("TAMBAH DATA BARANG", "Pilih kelompok barang untuk item baru:");
    if (idkelompok == -1) {
        return;
    }

    Item baru;
    strcpy(baru.kelompok, DAFTAR_KELOMPOK[idkelompok]);

    buatheader("TAMBAH DATA BARANG");
    printf("Kelompok : %s\n", baru.kelompok);
    printf("Catatan  : Nama maks %d, deskripsi maks %d karakter (tanpa '|').\n", MAX_NAMA - 1, MAX_DESKRIPSI - 1);
    printf("           Harga berupa angka bulat positif tanpa titik/koma.\n\n");

    if (!bacateks("Nama barang : ", baru.nama, MAX_NAMA, 1)) {
        return;
    }
    if (!konfirmasiduplikat(daftar, *jumlah, baru.kelompok, baru.nama, -1)) {
        infokembali("Penambahan data dibatalkan.");
        return;
    }
    if (!bacateks("Deskripsi   : ", baru.deskripsi, MAX_DESKRIPSI, 1)) {
        return;
    }
    if (bacaharga("Harga (Rp)  : ", &baru.harga, 1) != 1) {
        return;
    }

    buatheader("KONFIRMASI TAMBAH DATA");
    cetakblokitem("Periksa kembali data sebelum disimpan:", &baru);
    if (!konfirmasi("Simpan data ini? (Y/N): ")) {
        infokembali("Penambahan data dibatalkan.");
        return;
    }

    daftar[*jumlah] = baru;
    (*jumlah)++;
    if (simpandata(daftar, *jumlah)) {
        printf("\nData berhasil ditambahkan dan disimpan ke %s.\n", NAMA_FILE);
    }
    jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
}

void ubahdata(Item daftar[], int jumlah) {
    int iditem = pilihitemdarikelompok("UBAH DATA BARANG",
                                       "Pilih kelompok barang yang akan diubah:", daftar, jumlah);
    if (iditem == -1) {
        return;
    }

    const char *opsiubah[] = {
        "1. Ubah Nama Barang",
        "2. Ubah Deskripsi",
        "3. Ubah Harga",
        "4. Ubah Semua (Nama, Deskripsi, Harga)",
        "0. Batal / Kembali"
    };
    int idmode = pilihopsi("UBAH DATA BARANG", "Pilih bagian yang akan diubah:",
                           &daftar[iditem], opsiubah, NULL, 5, "1234", 4,
                           "Tekan 1-4 untuk memilih, atau 0 untuk batal");
    if (idmode == 4) {
        return;
    }

    int mode = idmode + 1;
    Item lama = daftar[iditem];
    Item baru = lama;
    char cadangan[MAX_DESKRIPSI];

    buatheader("UBAH DATA BARANG");
    cetakblokitem("Data saat ini:", &lama);
    printf("Kosongkan (langsung Enter) untuk mempertahankan nilai lama.\n\n");

    if (mode == 1 || mode == 4) {
        if (!bacateks("Nama baru      : ", cadangan, MAX_NAMA, 0)) {
            return;
        }
        if (cadangan[0] != '\0') {
            if (!konfirmasiduplikat(daftar, jumlah, lama.kelompok, cadangan, iditem)) {
                infokembali("Pengubahan data dibatalkan.");
                return;
            }
            strcpy(baru.nama, cadangan);
        }
    }
    if (mode == 2 || mode == 4) {
        if (!bacateks("Deskripsi baru : ", cadangan, MAX_DESKRIPSI, 0)) {
            return;
        }
        if (cadangan[0] != '\0') {
            strcpy(baru.deskripsi, cadangan);
        }
    }
    if (mode == 3 || mode == 4) {
        long long hargabaru = lama.harga;
        int status = bacaharga("Harga baru (Rp): ", &hargabaru, 0);
        if (status == 0) {
            return;
        }
        if (status == 1) {
            baru.harga = hargabaru;
        }
    }

    if (strcmp(baru.nama, lama.nama) == 0 &&
        strcmp(baru.deskripsi, lama.deskripsi) == 0 &&
        baru.harga == lama.harga) {
        infokembali("Tidak ada perubahan yang dilakukan.");
        return;
    }

    buatheader("KONFIRMASI PERUBAHAN DATA");
    cetakblokitem("Sebelum diubah:", &lama);
    cetakblokitem("Setelah diubah:", &baru);
    if (!konfirmasi("Simpan perubahan ini? (Y/N): ")) {
        infokembali("Perubahan dibatalkan.");
        return;
    }

    daftar[iditem] = baru;
    if (simpandata(daftar, jumlah)) {
        printf("\nData berhasil diperbarui dan disimpan ke %s.\n", NAMA_FILE);
    }
    jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
}

void hapusdata(Item daftar[], int *jumlah) {
    int iditem = pilihitemdarikelompok("HAPUS DATA BARANG",
                                       "Pilih kelompok barang yang akan dihapus:", daftar, *jumlah);
    if (iditem == -1) {
        return;
    }

    char namahapus[MAX_NAMA];
    strcpy(namahapus, daftar[iditem].nama);

    buatheader("KONFIRMASI HAPUS DATA");
    cetakblokitem("Data yang akan dihapus:", &daftar[iditem]);
    if (!konfirmasi("Yakin ingin menghapus data ini? (Y/N): ")) {
        infokembali("Penghapusan dibatalkan.");
        return;
    }

    for (int i = iditem; i < *jumlah - 1; i++) {
        daftar[i] = daftar[i + 1];
    }
    (*jumlah)--;

    if (simpandata(daftar, *jumlah)) {
        printf("\nData \"%s\" berhasil dihapus dan %s diperbarui.\n", namahapus, NAMA_FILE);
    }
    jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
}

void tampilkandata(const Item daftar[], int jumlah) {
    char hargateks[40];
    buatheader("DAFTAR INVENTORY TOKO BANGUNAN (PER KELOMPOK)");

    if (jumlah == 0) {
        infokembali("Inventory masih kosong.");
        return;
    }

    printf("Total data tersimpan : %d / %d item\n", jumlah, MAX_ITEM);

    for (int k = 0; k < JUMLAH_KELOMPOK; k++) {
        int nomor = 0;
        printf("\n------------------------------------------------------------\n");
        printf("[%d] KELOMPOK: %s\n", k + 1, DAFTAR_KELOMPOK[k]);
        printf("------------------------------------------------------------\n");

        for (int i = 0; i < jumlah; i++) {
            if (!samateks(daftar[i].kelompok, DAFTAR_KELOMPOK[k])) {
                continue;
            }
            nomor++;
            rupiah(daftar[i].harga, hargateks, sizeof(hargateks));
            if (nomor > 1) {
                printf("\n");
            }
            printf("  %d. %s\n", nomor, daftar[i].nama);
            printf("     Harga     : %s\n", hargateks);
            cetakdeskripsi(daftar[i].deskripsi, 43);
        }
        if (nomor == 0) {
            printf("  (Belum ada data pada kelompok ini)\n");
        }
    }

    printf("\nTips: Jika daftar terlalu panjang, silahkan scroll layar ke atas untuk melihat barang yang lain\n");
    jedatulisan("Tekan sembarang tombol untuk kembali ke menu utama...");
}

int main(void) {
    Item daftar[MAX_ITEM];
    int jumlah = muatdata(daftar, MAX_ITEM);
    int berjalan = 1;
    const char *menuutamaopsi[] = {
        "(T)ambah Data",
        "(U)bah Data",
        "(H)apus Data",
        "Tampi(l)kan Data",
        "(K)eluar"
    };

    while (berjalan) {
        char infojumlah[60];
        snprintf(infojumlah, sizeof(infojumlah),
                 "Jumlah data tersimpan : %d / %d item\n\nMenu Utama:", jumlah, MAX_ITEM);
        int pilihan = pilihopsi("INVENTORY TOKO BANGUNAN", infojumlah, NULL,
                                menuutamaopsi, NULL, 5, "tuhlk", -1,
                                "Tekan T, U, H, L, atau K");

        switch (pilihan) {
            case 0: tambahdata(daftar, &jumlah); break;
            case 1: ubahdata(daftar, jumlah); break;
            case 2: hapusdata(daftar, &jumlah); break;
            case 3: tampilkandata(daftar, jumlah); break;
            case 4:
                buatheader("KELUAR PROGRAM");
                printf("Terima kasih telah menggunakan aplikasi Inventory Toko Bangunan.\n");
                berjalan = 0;
                break;
        }
    }

    return 0;
}