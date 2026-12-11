#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int cipher_encode(const char *src_name, const char *dst_name, const char *passphrase) {
    FILE *src = fopen(src_name, "rb");
    if (!src) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst = fopen(dst_name, "wb");
    if (!dst) {
        perror("Errore apertura file in scrittura");
        fclose(src);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (!RAND_bytes(salt_ptr, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dst) != 8 || fwrite(salt_ptr, 1, 8, dst) != 8) {
        perror("Errore scrittura header");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = input_buffer;
    unsigned char *out_ptr = output_buffer;
    int read_len, write_len;

    for (;;) {
        read_len = fread(in_ptr, 1, BUFFER_SIZE, src);
        if (read_len <= 0) break;

        if (EVP_EncryptUpdate(ctx, out_ptr, &write_len, in_ptr, read_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(src);
            fclose(dst);
            return -1;
        }
        fwrite(out_ptr, 1, write_len, dst);
    }

    if (EVP_EncryptFinal_ex(ctx, out_ptr, &write_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }
    fwrite(out_ptr, 1, write_len, dst);

    EVP_CIPHER_CTX_free(ctx);
    fclose(src);
    fclose(dst);
    return 0;
}

int cipher_decode(const char *src_name, const char *dst_name, const char *passphrase) {
    FILE *src = fopen(src_name, "rb");
    if (!src) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst = fopen(dst_name, "wb");
    if (!dst) {
        perror("Errore apertura file in scrittura");
        fclose(src);
        return -1;
    }

    char hdr[8];
    char *hdr_ptr = hdr;
    if (fread(hdr_ptr, 1, 8, src) != 8) {
        perror("Errore lettura header");
        fclose(src);
        fclose(dst);
        return -1;
    }
    if (strncmp(hdr_ptr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (fread(salt_ptr, 1, 8, src) != 8) {
        perror("Errore lettura salt");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = input_buffer;
    unsigned char *out_ptr = output_buffer;
    int read_len, write_len;

    for (;;) {
        read_len = fread(in_ptr, 1, BUFFER_SIZE, src);
        if (read_len <= 0) break;

        if (EVP_DecryptUpdate(ctx, out_ptr, &write_len, in_ptr, read_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(src);
            fclose(dst);
            return -1;
        }
        fwrite(out_ptr, 1, write_len, dst);
    }

    if (EVP_DecryptFinal_ex(ctx, out_ptr, &write_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }
    fwrite(out_ptr, 1, write_len, dst);

    EVP_CIPHER_CTX_free(ctx);
    fclose(src);
    fclose(dst);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", *argv);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = *(argv + 1);
    const char *dir_name = *(argv + 2);
    const char *pass = *(argv + 3);

    DIR *dp = opendir(dir_name);
    if (!dp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *de;
    char in_path[1024];
    char out_path[1024];

    for (;;) {
        de = readdir(dp);
        if (de == NULL) break;

        if (de->d_type == DT_REG) {
            snprintf(in_path, sizeof(in_path), "%s/%s", dir_name, de->d_name);

            if (strcmp(op, "enc") == 0) {
                snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_name, de->d_name);
                printf("Cifratura del file: %s\n", in_path);
                if (cipher_encode(in_path, out_path, pass) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
                }
            } else if (strcmp(op, "dec") == 0) {
                char base_name[512];
                char *base_ptr = base_name;
                strncpy(base_ptr, de->d_name, sizeof(base_name));
                *(base_ptr + sizeof(base_name) - 1) = '\0';

                char *dot = strrchr(base_ptr, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }

                snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_name, base_ptr);
                printf("Decifratura del file: %s\n", in_path);
                if (cipher_decode(in_path, out_path, pass) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op);
                closedir(dp);
                return 1;
            }
        }
    }

    closedir(dp);
    return 0;
}