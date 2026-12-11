#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int length_backward(const char *str) {
    const char *end = str;
    while (*end) end++;
    int len = 0;
    while (end != str) {
        end--;
        len++;
    }
    return len;
}

char *find_last_char_backward(char *str, int ch) {
    char *end = str;
    while (*end) end++;
    while (end != str) {
        end--;
        if (*end == (char)ch) return end;
    }
    return NULL;
}

int compare_backward(const char *a, const char *b, int n) {
    for (int i = n - 1; i >= 0; i--) {
        if (a[i] != b[i]) return (unsigned char)a[i] - (unsigned char)b[i];
    }
    return 0;
}

int encrypt_file_x(const char *source_path, const char *dest_path, const char *passwd) {
    FILE *src_file = fopen(source_path, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(dest_path, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dst_file) != 8 || fwrite(salt_bytes, 1, 8, dst_file) != 8) {
        perror("Errore scrittura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passwd, length_backward(passwd), 1, key_bytes, iv_bytes)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    int block_sizes[1];
    block_sizes[0] = EVP_CIPHER_block_size(EVP_aes_256_cbc());
    unsigned char output_buffer[BUFFER_SIZE - (-block_sizes[0])];
    int input_lengths[1], output_lengths[1];

    do {
        input_lengths[0] = fread(input_buffer, 1, BUFFER_SIZE, src_file);
        if (input_lengths[0] > 0) {
            if (EVP_EncryptUpdate(cipher_ctx, output_buffer, output_lengths, input_buffer, input_lengths[0]) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(src_file);
                fclose(dst_file);
                return -1;
            }
            fwrite(output_buffer, 1, output_lengths[0], dst_file);
        }
    } while (input_lengths[0] > 0);

    if (EVP_EncryptFinal_ex(cipher_ctx, output_buffer, output_lengths) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(output_buffer, 1, output_lengths[0], dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int decrypt_file_x(const char *source_path, const char *dest_path, const char *passwd) {
    FILE *src_file = fopen(source_path, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(dest_path, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, src_file) != 8) {
        perror("Errore lettura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    if (compare_backward(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, src_file) != 8) {
        perror("Errore lettura salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passwd, length_backward(passwd), 1, key_bytes, iv_bytes)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    int block_sizes[1];
    block_sizes[0] = EVP_CIPHER_block_size(EVP_aes_256_cbc());
    unsigned char output_buffer[BUFFER_SIZE - (-block_sizes[0])];
    int input_lengths[1], output_lengths[1];

    do {
        input_lengths[0] = fread(input_buffer, 1, BUFFER_SIZE, src_file);
        if (input_lengths[0] > 0) {
            if (EVP_DecryptUpdate(cipher_ctx, output_buffer, output_lengths, input_buffer, input_lengths[0]) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(src_file);
                fclose(dst_file);
                return -1;
            }
            fwrite(output_buffer, 1, output_lengths[0], dst_file);
        }
    } while (input_lengths[0] > 0);

    if (EVP_DecryptFinal_ex(cipher_ctx, output_buffer, output_lengths) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(output_buffer, 1, output_lengths[0], dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *action = argv[1];
    const char *directory = argv[2];
    const char *secret = argv[3];
    DIR *dir_stream = opendir(directory);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char src_path[1024];
    char dst_path[1024];

    for (dir_entry = readdir(dir_stream); dir_entry != NULL; dir_entry = readdir(dir_stream)) {
        if (dir_entry->d_type == DT_REG) {
            snprintf(src_path, sizeof(src_path), "%s/%s", directory, dir_entry->d_name);

            if (strcmp(action, "enc") == 0) {
                snprintf(dst_path, sizeof(dst_path), "%s/%s.enc", directory, dir_entry->d_name);
                printf("Cifratura del file: %s\n", src_path);
                if (encrypt_file_x(src_path, dst_path, secret) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", src_path);
                }
            } else if (strcmp(action, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                base_name[sizeof(base_name)-1] = '\0';
                char *dot = find_last_char_backward(base_name, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(dst_path, sizeof(dst_path), "%s/%s.dec", directory, base_name);
                printf("Decifratura del file: %s\n", src_path);
                if (decrypt_file_x(src_path, dst_path, secret) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", src_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", action);
                closedir(dir_stream);
                return 1;
            }
        }
    }
    closedir(dir_stream);
    return 0;
}