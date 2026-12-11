#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int process_encrypt(const char *src_path, const char *dst_path, const char *pass_phrase) {
    FILE *in_stream = fopen(src_path, "rb");
    if (!in_stream) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_stream = fopen(dst_path, "wb");
    if (!out_stream) {
        perror("Errore apertura file in scrittura");
        fclose(in_stream);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    /* Scrive header "Salted__" seguito dal salt. */
    if (fwrite("Salted__", 1, 8, out_stream) != 8 || fwrite(salt_bytes, 1, 8, out_stream) != 8) {
        perror("Errore scrittura header");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char key_material[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char *)pass_phrase, strlen(pass_phrase), 1, key_material, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_material, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long read_len;
    int write_len;

    while ((read_len = (long)fread(read_buf, 1, BUFFER_SIZE, in_stream)) > 0) {
        if (EVP_EncryptUpdate(cipher_ctx, write_buf, &write_len, read_buf, (int)read_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_stream);
            fclose(out_stream);
            return -1;
        }
        fwrite(write_buf, 1, (size_t)write_len, out_stream);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, write_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    fwrite(write_buf, 1, (size_t)write_len, out_stream);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_stream);
    fclose(out_stream);
    return 0;
}

int process_decrypt(const char *src_path, const char *dst_path, const char *pass_phrase) {
    FILE *in_stream = fopen(src_path, "rb");
    if (!in_stream) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_stream = fopen(dst_path, "wb");
    if (!out_stream) {
        perror("Errore apertura file in scrittura");
        fclose(in_stream);
        return -1;
    }

    char magic_hdr[8];
    if (fread(magic_hdr, 1, 8, in_stream) != 8) {
        perror("Errore lettura header");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    if (strncmp(magic_hdr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, in_stream) != 8) {
        perror("Errore lettura salt");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char key_material[32], iv_bytes[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char *)pass_phrase, strlen(pass_phrase), 1, key_material, iv_bytes)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_material, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long read_len;
    int write_len;

    while ((read_len = (long)fread(read_buf, 1, BUFFER_SIZE, in_stream)) > 0) {
        if (EVP_DecryptUpdate(cipher_ctx, write_buf, &write_len, read_buf, (int)read_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_stream);
            fclose(out_stream);
            return -1;
        }
        fwrite(write_buf, 1, (size_t)write_len, out_stream);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, write_buf, &write_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    fwrite(write_buf, 1, (size_t)write_len, out_stream);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_stream);
    fclose(out_stream);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op_name = argv[1];
    const char *dir_path = argv[2];
    const char *pass_phrase = argv[3];
    DIR *dir_handle = opendir(dir_path);
    if (!dir_handle) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char src_path[1024];
    char dst_path[1024];

    while ((dir_entry = readdir(dir_handle)) != NULL) {
        /* Processa solo file regolari. */
        if (dir_entry->d_type == DT_REG) {
            snprintf(src_path, sizeof(src_path), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(op_name, "enc") == 0) {
                snprintf(dst_path, sizeof(dst_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", src_path);
                if (process_encrypt(src_path, dst_path, pass_phrase) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", src_path);
                }
            } else if (strcmp(op_name, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                base_name[sizeof(base_name) - 1] = '\0';
                char *ext_pos = strrchr(base_name, '.');
                if (ext_pos && strcmp(ext_pos, ".enc") == 0) {
                    *ext_pos = '\0';
                }
                snprintf(dst_path, sizeof(dst_path), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", src_path);
                if (process_decrypt(src_path, dst_path, pass_phrase) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", src_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op_name);
                closedir(dir_handle);
                return 1;
            }
        }
    }
    closedir(dir_handle);
    return 0;
}