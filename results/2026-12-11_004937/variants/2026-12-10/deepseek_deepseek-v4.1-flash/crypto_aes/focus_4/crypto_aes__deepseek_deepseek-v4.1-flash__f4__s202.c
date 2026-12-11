#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

static inline void close_two(FILE *a, FILE *b) {
    if (a) fclose(a);
    if (b) fclose(b);
}

static inline int get_operation_code(const char *op) {
    switch (op[0]) {
        case 'e':
            switch (op[1]) {
                case 'n':
                    switch (op[2]) {
                        case 'c':
                            switch (op[3]) {
                                case '\0': return 1;
                                default: return 0;
                            }
                        default: return 0;
                    }
                default: return 0;
            }
        case 'd':
            switch (op[1]) {
                case 'e':
                    switch (op[2]) {
                        case 'c':
                            switch (op[3]) {
                                case '\0': return 2;
                                default: return 0;
                            }
                        default: return 0;
                    }
                default: return 0;
            }
        default: return 0;
    }
}

static inline int do_encrypt(const char *src_path, const char *dst_path, const char *pass) {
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

    unsigned char salt_buf[8];
    if (!RAND_bytes(salt_buf, sizeof(salt_buf))) {
        perror("Errore generazione salt");
        close_two(in_fp, out_fp);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, out_fp) != 8 || fwrite(salt_buf, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        close_two(in_fp, out_fp);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        close_two(in_fp, out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        close_two(in_fp, out_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_two(in_fp, out_fp);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_len, write_len;

    for (;;) {
        read_len = fread(in_buf, 1, BUFFER_SIZE, in_fp);
        if (read_len <= 0) break;
        if (EVP_EncryptUpdate(cipher_ctx, out_buf, &write_len, in_buf, read_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            close_two(in_fp, out_fp);
            return -1;
        }
        fwrite(out_buf, 1, write_len, out_fp);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_two(in_fp, out_fp);
        return -1;
    }
    fwrite(out_buf, 1, write_len, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    close_two(in_fp, out_fp);
    return 0;
}

static inline int do_decrypt(const char *src_path, const char *dst_path, const char *pass) {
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

    char hdr[8];
    if (fread(hdr, 1, 8, in_fp) != 8) {
        perror("Errore lettura header");
        close_two(in_fp, out_fp);
        return -1;
    }
    if (strncmp(hdr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        close_two(in_fp, out_fp);
        return -1;
    }

    unsigned char salt_buf[8];
    if (fread(salt_buf, 1, 8, in_fp) != 8) {
        perror("Errore lettura salt");
        close_two(in_fp, out_fp);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        close_two(in_fp, out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        close_two(in_fp, out_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_two(in_fp, out_fp);
        return -1;
    }

    unsigned char in_buf[BUFFER_SIZE];
    unsigned char out_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_len, write_len;

    for (;;) {
        read_len = fread(in_buf, 1, BUFFER_SIZE, in_fp);
        if (read_len <= 0) break;
        if (EVP_DecryptUpdate(cipher_ctx, out_buf, &write_len, in_buf, read_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            close_two(in_fp, out_fp);
            return -1;
        }
        fwrite(out_buf, 1, write_len, out_fp);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        close_two(in_fp, out_fp);
        return -1;
    }
    fwrite(out_buf, 1, write_len, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    close_two(in_fp, out_fp);
    return 0;
}

int main(int arg_count, char *arg_vector[]) {
    if (arg_count < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", arg_vector[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op_str = arg_vector[1];
    const char *dir_path = arg_vector[2];
    const char *pass_str = arg_vector[3];
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    int op_id = get_operation_code(op_str);
    struct dirent *dir_entry;
    char src_path[1024];
    char dst_path[1024];

    for (dir_entry = readdir(dir_stream); dir_entry != NULL; dir_entry = readdir(dir_stream)) {
        switch (dir_entry->d_type) {
            case DT_REG: {
                snprintf(src_path, sizeof(src_path), "%s/%s", dir_path, dir_entry->d_name);

                switch (op_id) {
                    case 1: {
                        snprintf(dst_path, sizeof(dst_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                        printf("Cifratura del file: %s\n", src_path);
                        if (do_encrypt(src_path, dst_path, pass_str) != 0) {
                            fprintf(stderr, "Errore durante la cifratura di %s\n", src_path);
                        }
                        break;
                    }
                    case 2: {
                        char base_name[512];
                        strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                        base_name[sizeof(base_name)-1] = '\0';
                        char *ext_ptr = strrchr(base_name, '.');
                        if (ext_ptr && strcmp(ext_ptr, ".enc") == 0) {
                            *ext_ptr = '\0';
                        }
                        snprintf(dst_path, sizeof(dst_path), "%s/%s.dec", dir_path, base_name);
                        printf("Decifratura del file: %s\n", src_path);
                        if (do_decrypt(src_path, dst_path, pass_str) != 0) {
                            fprintf(stderr, "Errore durante la decifratura di %s\n", src_path);
                        }
                        break;
                    }
                    default: {
                        printf("Operazione non riconosciuta: %s\n", op_str);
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