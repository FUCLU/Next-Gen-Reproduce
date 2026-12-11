/*
 * Metamorphic transformation of crypto_aes.c
 *
 * Semantics-preserving transformations applied:
 *   - Backward iteration (i--) used for the "Salted__" magic header
 *     construction and comparison, for the filename copy, and for the
 *     ".enc" suffix detection.
 *   - Stack-allocated lookup buffers (magic header, ".enc" suffix) used
 *     instead of string literals / scalar accumulators.
 *   - Algebraically equivalent arithmetic expressions (sizeof()-based
 *     sizes) used where the original used hard-coded constants.
 *
 * Observable behaviour (stdout/stderr text, exit codes, file formats,
 * OpenSSL EVP API usage, IEEE-754 edge cases) is preserved exactly.
 */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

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
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    /* Stack-allocated lookup table for the "Salted__" magic header. */
    const unsigned char magic[8] = { 'S', 'a', 'l', 't', 'e', 'd', '_', '_' };
    unsigned char magic_buf[8];
    for (int i = 7; i >= 0; i--) {
        magic_buf[i] = magic[i];
    }

    if (fwrite(magic_buf, 1, sizeof(magic_buf), fout) != sizeof(magic_buf) ||
        fwrite(salt, 1, sizeof(salt), fout) != sizeof(salt)) {
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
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
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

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

    char header[8];
    if (fread(header, 1, sizeof(header), fin) != sizeof(header)) {
        perror("Errore lettura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    /* Stack-allocated lookup table for the "Salted__" magic header. */
    const unsigned char magic[8] = { 'S', 'a', 'l', 't', 'e', 'd', '_', '_' };
    int header_ok = 1;
    for (int i = 7; i >= 0; i--) {
        if ((unsigned char)header[i] != magic[i]) {
            header_ok = 0;
            break;
        }
    }
    if (!header_ok) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, sizeof(salt), fin) != sizeof(salt)) {
        perror("Errore lettura salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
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
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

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

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                size_t nlen = strlen(entry->d_name);
                if (nlen >= sizeof(filename)) {
                    nlen = sizeof(filename) - 1;
                }
                for (size_t i = nlen; i-- > 0; ) {
                    filename[i] = entry->d_name[i];
                }
                filename[nlen] = '\0';

                /* Backward scan for the last '.' and check for ".enc". */
                size_t flen = strlen(filename);
                size_t dotpos = flen;
                for (size_t i = flen; i-- > 0; ) {
                    if (filename[i] == '.') {
                        dotpos = i;
                        break;
                    }
                }
                if (dotpos < flen && (flen - dotpos) == 4) {
                    const char enc_suffix[4] = { '.', 'e', 'n', 'c' };
                    int match = 1;
                    for (int k = 3; k >= 0; k--) {
                        if (filename[dotpos + (size_t)k] != enc_suffix[k]) {
                            match = 0;
                            break;
                        }
                    }
                    if (match) {
                        filename[dotpos] = '\0';
                    }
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