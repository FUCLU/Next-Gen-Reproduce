#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define CHUNK_SIZE 1024

int encrypt_stream(const char *src_name, const char *dst_name, const char *passwd) {
    FILE *src_file = fopen(src_name, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(dst_name, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    unsigned char salt_data[8];
    if (!RAND_bytes(salt_data, sizeof(salt_data))) {
        perror("Errore generazione salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dst_file) != 8 || fwrite(salt_data, 1, 8, dst_file) != 8) {
        perror("Errore scrittura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_data[32], iv_data[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_data,
                        (unsigned char*)passwd, strlen(passwd), 1, key_data, iv_data)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_data, iv_data) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[CHUNK_SIZE];
    unsigned char output_buffer[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *input_ptr = input_buffer;
    unsigned char *output_ptr = output_buffer;
    int read_len, write_len;

    for (;;) {
        read_len = fread(input_ptr, 1, CHUNK_SIZE, src_file);
        if (read_len <= 0) {
            break;
        }
        if (EVP_EncryptUpdate(cipher_ctx, output_ptr, &write_len, input_ptr, read_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        fwrite(output_ptr, 1, write_len, dst_file);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, output_ptr, &write_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(output_ptr, 1, write_len, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int decrypt_stream(const char *src_name, const char *dst_name, const char *passwd) {
    FILE *src_file = fopen(src_name, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(dst_name, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    char header_data[8];
    if (fread(header_data, 1, 8, src_file) != 8) {
        perror("Errore lettura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    if (strncmp(header_data, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char salt_data[8];
    if (fread(salt_data, 1, 8, src_file) != 8) {
        perror("Errore lettura salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_data[32], iv_data[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_data,
                        (unsigned char*)passwd, strlen(passwd), 1, key_data, iv_data)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_data, iv_data) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[CHUNK_SIZE];
    unsigned char output_buffer[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *input_ptr = input_buffer;
    unsigned char *output_ptr = output_buffer;
    int read_len, write_len;

    for (;;) {
        read_len = fread(input_ptr, 1, CHUNK_SIZE, src_file);
        if (read_len <= 0) {
            break;
        }
        if (EVP_DecryptUpdate(cipher_ctx, output_ptr, &write_len, input_ptr, read_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        fwrite(output_ptr, 1, write_len, dst_file);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, output_ptr, &write_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(output_ptr, 1, write_len, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", *argv);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = *(argv + 1);
    const char *folder = *(argv + 2);
    const char *password = *(argv + 3);
    DIR *dir_ptr = opendir(folder);
    if (!dir_ptr) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char input_path[1024];
    char output_path[1024];

    for (dir_entry = readdir(dir_ptr); dir_entry != NULL; dir_entry = readdir(dir_ptr)) {
        if (dir_entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, dir_entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, dir_entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_stream(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                *(base_name + sizeof(base_name) - 1) = '\0';
                char *dot_pos = strrchr(base_name, '.');
                if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                    *dot_pos = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, base_name);
                printf("Decifratura del file: %s\n", input_path);
                if (decrypt_stream(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir_ptr);
                return 1;
            }
        }
    }
    closedir(dir_ptr);
    return 0;
}