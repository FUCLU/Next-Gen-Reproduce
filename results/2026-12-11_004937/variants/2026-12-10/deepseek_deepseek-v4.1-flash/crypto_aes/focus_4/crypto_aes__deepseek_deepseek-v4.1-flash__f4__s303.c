#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

static inline int op_code(const char *s) {
    switch (s[0]) {
        case 'e':
            switch (s[1]) {
                case 'n':
                    switch (s[2]) {
                        case 'c':
                            switch (s[3]) {
                                case '\0': return 1;
                                default: return 0;
                            }
                        default: return 0;
                    }
                default: return 0;
            }
        case 'd':
            switch (s[1]) {
                case 'e':
                    switch (s[2]) {
                        case 'c':
                            switch (s[3]) {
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

static inline int encode_file(const char *src_path, const char *dst_path, const char *pass) {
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
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, out_fp) != 8 || fwrite(salt_bytes, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    for (bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp);
         bytes_read > 0;
         bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp)) {
        if (EVP_EncryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_fp);
            fclose(out_fp);
            return -1;
        }
        fwrite(write_buf, 1, bytes_written, out_fp);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

static inline int decode_file(const char *src_path, const char *dst_path, const char *pass) {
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

    char magic[8];
    if (fread(magic, 1, 8, in_fp) != 8) {
        perror("Errore lettura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    if (strncmp(magic, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, in_fp) != 8) {
        perror("Errore lettura salt");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    for (bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp);
         bytes_read > 0;
         bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp)) {
        if (EVP_DecryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_fp);
            fclose(out_fp);
            return -1;
        }
        fwrite(write_buf, 1, bytes_written, out_fp);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = argv[1];
    const char *dir_path = argv[2];
    const char *pass = argv[3];
    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dirent_ptr;
    char full_in_path[1024];
    char full_out_path[1024];

    for (dirent_ptr = readdir(dirp); dirent_ptr != NULL; dirent_ptr = readdir(dirp)) {
        if (dirent_ptr->d_type == DT_REG) {
            snprintf(full_in_path, sizeof(full_in_path), "%s/%s", dir_path, dirent_ptr->d_name);

            switch (op_code(op)) {
                case 1: // enc
                    snprintf(full_out_path, sizeof(full_out_path), "%s/%s.enc", dir_path, dirent_ptr->d_name);
                    printf("Cifratura del file: %s\n", full_in_path);
                    if (encode_file(full_in_path, full_out_path, pass) != 0) {
                        fprintf(stderr, "Errore durante la cifratura di %s\n", full_in_path);
                    }
                    break;
                case 2: // dec
                {
                    char base_name[512];
                    strncpy(base_name, dirent_ptr->d_name, sizeof(base_name));
                    base_name[sizeof(base_name)-1] = '\0';
                    char *ext_ptr = strrchr(base_name, '.');
                    if (ext_ptr && strcmp(ext_ptr, ".enc") == 0) {
                        *ext_ptr = '\0';
                    }
                    snprintf(full_out_path, sizeof(full_out_path), "%s/%s.dec", dir_path, base_name);
                    printf("Decifratura del file: %s\n", full_in_path);
                    if (decode_file(full_in_path, full_out_path, pass) != 0) {
                        fprintf(stderr, "Errore durante la decifratura di %s\n", full_in_path);
                    }
                    break;
                }
                default:
                    printf("Operazione non riconosciuta: %s\n", op);
                    closedir(dirp);
                    return 1;
            }
        }
    }
    closedir(dirp);
    return 0;
}