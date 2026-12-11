#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define CHUNK_SIZE 1024

static inline int encrypt_stream(const char *src_name, const char *dst_name, const char *pass) {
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
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dst) != 8 || fwrite(salt_bytes, 1, 8, dst) != 8) {
        perror("Errore scrittura header");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char read_buf[CHUNK_SIZE];
    unsigned char write_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(read_buf, 1, CHUNK_SIZE, src);
        if (bytes_read <= 0) break;
        if (EVP_EncryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src);
            fclose(dst);
            return -1;
        }
        fwrite(write_buf, 1, bytes_written, dst);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src);
    fclose(dst);
    return 0;
}

static inline int decrypt_stream(const char *src_name, const char *dst_name, const char *pass) {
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

    char header[8];
    if (fread(header, 1, 8, src) != 8) {
        perror("Errore lettura header");
        fclose(src);
        fclose(dst);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, src) != 8) {
        perror("Errore lettura salt");
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_bytes, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src);
        fclose(dst);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src);
        fclose(dst);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }

    unsigned char read_buf[CHUNK_SIZE];
    unsigned char write_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(read_buf, 1, CHUNK_SIZE, src);
        if (bytes_read <= 0) break;
        if (EVP_DecryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src);
            fclose(dst);
            return -1;
        }
        fwrite(write_buf, 1, bytes_written, dst);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src);
        fclose(dst);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src);
    fclose(dst);
    return 0;
}

int main(int arg_count, char *arg_values[]) {
    if (arg_count < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", arg_values[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = arg_values[1];
    const char *dir_path = arg_values[2];
    const char *pass = arg_values[3];
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char in_path[1024];
    char out_path[1024];

    int op_code = (strcmp(op, "enc") == 0) ? 1 : (strcmp(op, "dec") == 0) ? 2 : 0;

    for (dir_entry = readdir(dir_stream); dir_entry != NULL; dir_entry = readdir(dir_stream)) {
        switch (dir_entry->d_type) {
            case DT_REG: {
                snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, dir_entry->d_name);

                switch (op_code) {
                    case 1: {
                        snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                        printf("Cifratura del file: %s\n", in_path);
                        if (encrypt_stream(in_path, out_path, pass) != 0) {
                            fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
                        }
                        break;
                    }
                    case 2: {
                        char base_name[512];
                        strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                        base_name[sizeof(base_name)-1] = '\0';
                        char *dot_pos = strrchr(base_name, '.');
                        if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                            *dot_pos = '\0';
                        }
                        snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_path, base_name);
                        printf("Decifratura del file: %s\n", in_path);
                        if (decrypt_stream(in_path, out_path, pass) != 0) {
                            fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
                        }
                        break;
                    }
                    default: {
                        printf("Operazione non riconosciuta: %s\n", op);
                        closedir(dir_stream);
                        return 1;
                    }
                }
                break;
            }
            default:
                break;
        }
    }
    closedir(dir_stream);
    return 0;
}