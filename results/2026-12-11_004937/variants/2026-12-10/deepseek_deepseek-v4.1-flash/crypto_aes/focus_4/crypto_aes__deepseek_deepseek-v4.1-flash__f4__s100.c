#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define CHUNK_SIZE 1024

static inline int op_code(const char *op) {
    if (strcmp(op, "enc") == 0) return 1;
    if (strcmp(op, "dec") == 0) return 2;
    return 0;
}

static inline void close_both(FILE *a, FILE *b) {
    if (a) fclose(a);
    if (b) fclose(b);
}

int encrypt_file_alt(const char *src_path, const char *dst_path, const char *pass) {
    FILE *in_fp = fopen(src_path, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(dst_path, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        close_both(in_fp, out_fp);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, out_fp) != 8 || fwrite(salt_bytes, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        close_both(in_fp, out_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        close_both(in_fp, out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        close_both(in_fp, out_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_both(in_fp, out_fp);
        return -1;
    }

    unsigned char plain_buf[CHUNK_SIZE];
    unsigned char cipher_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_len, write_len;

    do {
        read_len = fread(plain_buf, 1, CHUNK_SIZE, in_fp);
        if (read_len > 0) {
            if (EVP_EncryptUpdate(cipher_ctx, cipher_buf, &write_len, plain_buf, read_len) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                close_both(in_fp, out_fp);
                return -1;
            }
            fwrite(cipher_buf, 1, write_len, out_fp);
        }
    } while (read_len > 0);

    if (EVP_EncryptFinal_ex(cipher_ctx, cipher_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_both(in_fp, out_fp);
        return -1;
    }
    fwrite(cipher_buf, 1, write_len, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    close_both(in_fp, out_fp);
    return 0;
}

int decrypt_file_alt(const char *src_path, const char *dst_path, const char *pass) {
    FILE *in_fp = fopen(src_path, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(dst_path, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, in_fp) != 8) {
        perror("Errore lettura header");
        close_both(in_fp, out_fp);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        close_both(in_fp, out_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, in_fp) != 8) {
        perror("Errore lettura salt");
        close_both(in_fp, out_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        close_both(in_fp, out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        close_both(in_fp, out_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_both(in_fp, out_fp);
        return -1;
    }

    unsigned char cipher_buf[CHUNK_SIZE];
    unsigned char plain_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_len, write_len;

    do {
        read_len = fread(cipher_buf, 1, CHUNK_SIZE, in_fp);
        if (read_len > 0) {
            if (EVP_DecryptUpdate(cipher_ctx, plain_buf, &write_len, cipher_buf, read_len) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                close_both(in_fp, out_fp);
                return -1;
            }
            fwrite(plain_buf, 1, write_len, out_fp);
        }
    } while (read_len > 0);

    if (EVP_DecryptFinal_ex(cipher_ctx, plain_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_both(in_fp, out_fp);
        return -1;
    }
    fwrite(plain_buf, 1, write_len, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    close_both(in_fp, out_fp);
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
    DIR *dir_ptr = opendir(folder);
    if (!dir_ptr) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char input_path[1024];
    char output_path[1024];

    for (dir_entry = readdir(dir_ptr); dir_entry != NULL; dir_entry = readdir(dir_ptr)) {
        switch (dir_entry->d_type) {
            case DT_REG: {
                snprintf(input_path, sizeof(input_path), "%s/%s", folder, dir_entry->d_name);

                int op = op_code(operation);
                switch (op) {
                    case 1:
                        snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, dir_entry->d_name);
                        printf("Cifratura del file: %s\n", input_path);
                        if (encrypt_file_alt(input_path, output_path, password) != 0) {
                            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                        }
                        break;
                    case 2: {
                        char filename[512];
                        strncpy(filename, dir_entry->d_name, sizeof(filename));
                        filename[sizeof(filename)-1] = '\0';
                        char *dot = strrchr(filename, '.');
                        if (dot && strcmp(dot, ".enc") == 0) {
                            *dot = '\0';
                        }
                        snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                        printf("Decifratura del file: %s\n", input_path);
                        if (decrypt_file_alt(input_path, output_path, password) != 0) {
                            fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                        }
                        break;
                    }
                    default:
                        printf("Operazione non riconosciuta: %s\n", operation);
                        closedir(dir_ptr);
                        return 1;
                }
                break;
            }
            default:
                break;
        }
    }
    closedir(dir_ptr);
    return 0;
}