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
    FILE *src_file = fopen(in_filename, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(out_filename, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (!RAND_bytes(salt_ptr, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    const char *header_str = "Salted__";
    if (fwrite(header_str, 1, 8, dst_file) != 8 || fwrite(salt_ptr, 1, 8, dst_file) != 8) {
        perror("Errore scrittura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_bytes[32];
    unsigned char iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)password, strlen(password), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *read_ptr = read_buf;
    unsigned char *write_ptr = write_buf;
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(read_ptr, 1, BUFFER_SIZE, src_file);
        if (bytes_read <= 0) break;
        if (EVP_EncryptUpdate(cipher_ctx, write_ptr, &bytes_written, read_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        fwrite(write_ptr, 1, bytes_written, dst_file);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, write_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(write_ptr, 1, bytes_written, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *src_file = fopen(in_filename, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(out_filename, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    char header_bytes[8];
    char *header_ptr = header_bytes;
    if (fread(header_ptr, 1, 8, src_file) != 8) {
        perror("Errore lettura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    if (strncmp(header_ptr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (fread(salt_ptr, 1, 8, src_file) != 8) {
        perror("Errore lettura salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_bytes[32];
    unsigned char iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)password, strlen(password), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *read_ptr = read_buf;
    unsigned char *write_ptr = write_buf;
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(read_ptr, 1, BUFFER_SIZE, src_file);
        if (bytes_read <= 0) break;
        if (EVP_DecryptUpdate(cipher_ctx, write_ptr, &bytes_written, read_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        fwrite(write_ptr, 1, bytes_written, dst_file);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, write_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(write_ptr, 1, bytes_written, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", *argv);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = *(argv + 1);
    const char *dir_path = *(argv + 2);
    const char *pass = *(argv + 3);
    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char in_path[1024];
    char out_path[1024];
    char *in_ptr = in_path;
    char *out_ptr = out_path;

    for (dir_entry = readdir(dirp); dir_entry != NULL; dir_entry = readdir(dirp)) {
        // Processa solo file regolari.
        if (dir_entry->d_type == DT_REG) {
            snprintf(in_ptr, sizeof(in_path), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(op, "enc") == 0) {
                snprintf(out_ptr, sizeof(out_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", in_ptr);
                if (encrypt_file(in_ptr, out_ptr, pass) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", in_ptr);
                }
            } else if (strcmp(op, "dec") == 0) {
                char base_name[512];
                char *base_ptr = base_name;
                strncpy(base_ptr, dir_entry->d_name, sizeof(base_name));
                *(base_ptr + sizeof(base_name) - 1) = '\0';
                char *dot_ptr = strrchr(base_ptr, '.');
                if (dot_ptr && strcmp(dot_ptr, ".enc") == 0) {
                    *dot_ptr = '\0';
                }
                snprintf(out_ptr, sizeof(out_path), "%s/%s.dec", dir_path, base_ptr);
                printf("Decifratura del file: %s\n", in_ptr);
                if (decrypt_file(in_ptr, out_ptr, pass) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", in_ptr);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op);
                closedir(dirp);
                return 1;
            }
        }
    }
    closedir(dirp);
    return 0;
}