#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUF_LEN 1024

int encrypt_file(const char *src_name, const char *dst_name, const char *passphrase) {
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

    unsigned char crypto_key[32], init_vec[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_data,
                        (unsigned char*)passphrase, strlen(passphrase), 1, crypto_key, init_vec)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, crypto_key, init_vec) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[BUF_LEN];
    unsigned char output_buffer[BUF_LEN + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long input_len, output_len;
    int api_out_len;

    for (input_len = fread(input_buffer, 1, BUF_LEN, src_file); input_len > 0; input_len = fread(input_buffer, 1, BUF_LEN, src_file)) {
        if (EVP_EncryptUpdate(cipher_ctx, output_buffer, &api_out_len, input_buffer, (int)input_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        output_len = api_out_len;
        fwrite(output_buffer, 1, output_len, dst_file);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, output_buffer, &api_out_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    output_len = api_out_len;
    fwrite(output_buffer, 1, output_len, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int decrypt_file(const char *src_name, const char *dst_name, const char *passphrase) {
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

    char file_header[8];
    if (fread(file_header, 1, 8, src_file) != 8) {
        perror("Errore lettura header");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    if (strncmp(file_header, "Salted__", 8) != 0) {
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

    unsigned char crypto_key[32], init_vec[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_data,
                        (unsigned char*)passphrase, strlen(passphrase), 1, crypto_key, init_vec)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, crypto_key, init_vec) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char input_buffer[BUF_LEN];
    unsigned char output_buffer[BUF_LEN + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long input_len, output_len;
    int api_out_len;

    for (input_len = fread(input_buffer, 1, BUF_LEN, src_file); input_len > 0; input_len = fread(input_buffer, 1, BUF_LEN, src_file)) {
        if (EVP_DecryptUpdate(cipher_ctx, output_buffer, &api_out_len, input_buffer, (int)input_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_file);
            fclose(dst_file);
            return -1;
        }
        output_len = api_out_len;
        fwrite(output_buffer, 1, output_len, dst_file);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, output_buffer, &api_out_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    output_len = api_out_len;
    fwrite(output_buffer, 1, output_len, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

int main(int arg_count, char *arg_values[]) {
    if (arg_count < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", arg_values[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *action = arg_values[1];
    const char *dir_path = arg_values[2];
    const char *passphrase = arg_values[3];
    DIR *dir_handle = opendir(dir_path);
    if (!dir_handle) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char full_input_path[1024];
    char full_output_path[1024];

    for (dir_entry = readdir(dir_handle); dir_entry != NULL; dir_entry = readdir(dir_handle)) {
        if (dir_entry->d_type == DT_REG) {
            snprintf(full_input_path, sizeof(full_input_path), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(action, "enc") == 0) {
                snprintf(full_output_path, sizeof(full_output_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", full_input_path);
                if (encrypt_file(full_input_path, full_output_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", full_input_path);
                }
            } else if (strcmp(action, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                base_name[sizeof(base_name)-1] = '\0';
                char *dot_pos = strrchr(base_name, '.');
                if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                    *dot_pos = '\0';
                }
                snprintf(full_output_path, sizeof(full_output_path), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", full_input_path);
                if (decrypt_file(full_input_path, full_output_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", full_input_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", action);
                closedir(dir_handle);
                return 1;
            }
        }
    }
    closedir(dir_handle);
    return 0;
}