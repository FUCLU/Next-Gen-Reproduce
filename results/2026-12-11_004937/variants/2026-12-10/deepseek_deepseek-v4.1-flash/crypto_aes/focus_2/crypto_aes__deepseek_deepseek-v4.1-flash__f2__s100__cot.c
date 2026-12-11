#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

/* Lunghezza della stringa calcolata senza strlen(). */
static size_t pw_len(const char *s) {
    const char *p = s;
    while (*p != '\0') {
        p++;
    }
    return (size_t)(p - s);
}

/* Confronto di stringhe con scansione all'indietro (equivalente a strcmp(a,b)==0). */
static int str_eq_rev(const char *a, const char *b) {
    size_t la = pw_len(a);
    size_t lb = pw_len(b);
    size_t i;
    if (la != lb) {
        return 0;
    }
    i = la;
    while (i-- > 0) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

/* Confronto di n byte con scansione all'indietro (equivalente a strncmp(a,b,n)==0). */
static int bytes_eq_rev(const unsigned char *a, const unsigned char *b, size_t n) {
    size_t i = n;
    while (i-- > 0) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

/* Costruisce "Salted__" in un buffer di stack tramite copia all'indietro. */
static void make_magic(unsigned char out[8]) {
    static const unsigned char src[8] = { 'S','a','l','t','e','d','_','_' };
    size_t i = 8;
    while (i-- > 0) {
        out[i] = src[i];
    }
}

/* Copia limitata equivalente a strncpy() + terminazione esplicita. */
static void copy_name(char *dst, const char *src, size_t cap) {
    size_t i = 0;
    while ((i + 1) < cap && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, (int)(sizeof(salt) / sizeof(salt[0])))) {
        perror("Errore generazione salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char magic[8];
    make_magic(magic);

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite(magic, 1, sizeof(magic) / sizeof(magic[0]), fout) != (sizeof(magic) / sizeof(magic[0])) ||
        fwrite(salt, 1, sizeof(salt) / sizeof(salt[0]), fout) != (sizeof(salt) / sizeof(salt[0]))) {
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, (int)pw_len(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    /* lens[0] = byte letti, lens[1] = byte prodotti */
    int lens[2];

    while ((lens[0] = (int)fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &lens[1], inbuf, lens[0]) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, (size_t)lens[1], fout);
    }

    if (EVP_EncryptFinal_ex(ctx, outbuf, &lens[1]) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, (size_t)lens[1], fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return -1;
    }

    unsigned char header[8];
    if (fread(header, 1, sizeof(header) / sizeof(header[0]), fin) != (sizeof(header) / sizeof(header[0]))) {
        perror("Errore lettura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char magic[8];
    make_magic(magic);

    if (!bytes_eq_rev(header, magic, sizeof(header) / sizeof(header[0]))) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, sizeof(salt) / sizeof(salt[0]), fin) != (sizeof(salt) / sizeof(salt[0]))) {
        perror("Errore lettura salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, (int)pw_len(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    /* lens[0] = byte letti, lens[1] = byte prodotti */
    int lens[2];

    while ((lens[0] = (int)fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &lens[1], inbuf, lens[0]) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, (size_t)lens[1], fout);
    }

    if (EVP_DecryptFinal_ex(ctx, outbuf, &lens[1]) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, (size_t)lens[1], fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folder = argv[2];
    const char *password = argv[3];
    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        // Processa solo file regolari.
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            if (str_eq_rev(operation, "enc")) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
            } else if (str_eq_rev(operation, "dec")) {
                char filename[512];
                copy_name(filename, entry->d_name, sizeof(filename));
                char *dot = NULL;
                {
                    /* Ricerca all'indietro dell'ultimo '.' (equivalente a strrchr). */
                    size_t i = pw_len(filename);
                    while (i-- > 0) {
                        if (filename[i] == '.') {
                            dot = filename + i;
                            break;
                        }
                    }
                }
                if (dot && str_eq_rev(dot, ".enc")) {
                    *dot = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                printf("Decifratura del file: %s\n", input_path);
                if (decrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir);
                return 1;
            }
        }
    }
    closedir(dir);
    return 0;
}