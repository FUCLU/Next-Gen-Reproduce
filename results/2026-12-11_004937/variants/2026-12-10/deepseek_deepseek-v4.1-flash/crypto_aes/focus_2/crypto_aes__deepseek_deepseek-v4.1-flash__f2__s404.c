#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

enum { BUF_SZ = 1 << 10 };
enum { BLOCK_SZ = 1 << 4 };

int encode_file(const char *src_path, const char *dst_path, const char *pass) {
    FILE *src_fp = fopen(src_path, "rb");
    if (!src_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_fp = fopen(dst_path, "wb");
    if (!dst_fp) {
        perror("Errore apertura file in scrittura");
        fclose(src_fp);
        return -1;
    }

    unsigned char salt_arr[8];
    if (!RAND_bytes(salt_arr, sizeof(salt_arr))) {
        perror("Errore generazione salt");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dst_fp) != 8 || fwrite(salt_arr, 1, 8, dst_fp) != 8) {
        perror("Errore scrittura header");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char key_arr[32], iv_arr[16];
    size_t pass_len[1];
    pass_len[0] = strlen(pass);
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_arr,
                        (unsigned char*)pass, pass_len[0], 1, key_arr, iv_arr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_arr, iv_arr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char in_buf[BUF_SZ];
    unsigned char out_buf[BUF_SZ + BLOCK_SZ];
    int in_len[1], out_len[1];

    while ((in_len[0] = fread(in_buf, 1, BUF_SZ, src_fp)) > 0) {
        if (EVP_EncryptUpdate(cipher_ctx, out_buf, &out_len[0], in_buf, in_len[0]) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_fp);
            fclose(dst_fp);
            return -1;
        }
        fwrite(out_buf, 1, out_len[0], dst_fp);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buf, &out_len[0]) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len[0], dst_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

int decode_file(const char *src_path, const char *dst_path, const char *pass) {
    FILE *src_fp = fopen(src_path, "rb");
    if (!src_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_fp = fopen(dst_path, "wb");
    if (!dst_fp) {
        perror("Errore apertura file in scrittura");
        fclose(src_fp);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, src_fp) != 8) {
        perror("Errore lettura header");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char salt_arr[8];
    if (fread(salt_arr, 1, 8, src_fp) != 8) {
        perror("Errore lettura salt");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char key_arr[32], iv_arr[16];
    size_t pass_len[1];
    pass_len[0] = strlen(pass);
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_arr,
                        (unsigned char*)pass, pass_len[0], 1, key_arr, iv_arr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_arr, iv_arr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char in_buf[BUF_SZ];
    unsigned char out_buf[BUF_SZ + BLOCK_SZ];
    int in_len[1], out_len[1];

    while ((in_len[0] = fread(in_buf, 1, BUF_SZ, src_fp)) > 0) {
        if (EVP_DecryptUpdate(cipher_ctx, out_buf, &out_len[0], in_buf, in_len[0]) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(src_fp);
            fclose(dst_fp);
            return -1;
        }
        fwrite(out_buf, 1, out_len[0], dst_fp);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buf, &out_len[0]) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len[0], dst_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

int main(int arg_count, char *arg_vec[]) {
    if (arg_count < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", arg_vec[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op_str = arg_vec[1];
    const char *dir_path = arg_vec[2];
    const char *pass_str = arg_vec[3];
    DIR *dir_ptr = opendir(dir_path);
    if (!dir_ptr) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char **entries = NULL;
    size_t entry_count = 0;

    while ((dir_entry = readdir(dir_ptr)) != NULL) {
        if (dir_entry->d_type == DT_REG) {
            entries = realloc(entries, (entry_count + 1) * sizeof(char*));
            entries[entry_count] = strdup(dir_entry->d_name);
            entry_count++;
        }
    }

    // Reverse entries to allow backward iteration in original order
    for (size_t i = 0; i < entry_count / 2; i++) {
        char *tmp = entries[i];
        entries[i] = entries[entry_count - 1 - i];
        entries[entry_count - 1 - i] = tmp;
    }

    char in_path[1024];
    char out_path[1024];

    // Backward iteration
    for (ssize_t i = (ssize_t)entry_count - 1; i >= 0; i--) {
        if (strcmp(op_str, "enc") == 0) {
            snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, entries[i]);
            snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_path, entries[i]);
            printf("Cifratura del file: %s\n", in_path);
            if (encode_file(in_path, out_path, pass_str) != 0) {
                fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
            }
        } else if (strcmp(op_str, "dec") == 0) {
            char base_name[512];
            strncpy(base_name, entries[i], sizeof(base_name));
            base_name[sizeof(base_name)-1] = '\0';
            char *dot_ptr = strrchr(base_name, '.');
            if (dot_ptr && strcmp(dot_ptr, ".enc") == 0) {
                *dot_ptr = '\0';
            }
            snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, entries[i]);
            snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_path, base_name);
            printf("Decifratura del file: %s\n", in_path);
            if (decode_file(in_path, out_path, pass_str) != 0) {
                fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
            }
        } else {
            printf("Operazione non riconosciuta: %s\n", op_str);
            for (size_t j = 0; j < entry_count; j++) {
                free(entries[j]);
            }
            free(entries);
            closedir(dir_ptr);
            return 1;
        }
    }

    for (size_t j = 0; j < entry_count; j++) {
        free(entries[j]);
    }
    free(entries);
    closedir(dir_ptr);
    return 0;
}