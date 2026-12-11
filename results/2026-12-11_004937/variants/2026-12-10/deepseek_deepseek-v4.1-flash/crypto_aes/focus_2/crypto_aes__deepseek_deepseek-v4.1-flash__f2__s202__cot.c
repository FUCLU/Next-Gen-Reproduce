#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *src_path, const char *dst_path, const char *pass) {
    FILE *in_file = fopen(src_path, "rb");
    if (!in_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_file = fopen(dst_path, "wb");
    if (!out_file) {
        perror("Errore apertura file in scrittura");
        fclose(in_file);
        return -1;
    }

    unsigned char salt_buf[8];
    if (!RAND_bytes(salt_buf, sizeof(salt_buf))) {
        perror("Errore generazione salt");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, out_file) != 8 || fwrite(salt_buf, 1, 8, out_file) != 8) {
        perror("Errore scrittura header");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[EVP_CIPHER_block_size(EVP_aes_256_cbc()) + BUFFER_SIZE];
    int bytes_read, bytes_written;

    while ((bytes_read = fread(in_buffer, 1, BUFFER_SIZE, in_file)) > 0) {
        if (EVP_EncryptUpdate(cipher_ctx, out_buffer, &bytes_written, in_buffer, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_file);
            fclose(out_file);
            return -1;
        }
        fwrite(out_buffer, 1, bytes_written, out_file);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buffer, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_file);
        fclose(out_file);
        return -1;
    }
    fwrite(out_buffer, 1, bytes_written, out_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_file);
    fclose(out_file);
    return 0;
}

int decrypt_file(const char *src_path, const char *dst_path, const char *pass) {
    FILE *in_file = fopen(src_path, "rb");
    if (!in_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_file = fopen(dst_path, "wb");
    if (!out_file) {
        perror("Errore apertura file in scrittura");
        fclose(in_file);
        return -1;
    }

    char magic[8];
    if (fread(magic, 1, 8, in_file) != 8) {
        perror("Errore lettura header");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }
    if (strncmp(magic, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    unsigned char salt_buf[8];
    if (fread(salt_buf, 1, 8, in_file) != 8) {
        perror("Errore lettura salt");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    unsigned char key_buf[32], iv_buf[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buf,
                        (unsigned char*)pass, strlen(pass), 1, key_buf, iv_buf)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_buf, iv_buf) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_file);
        fclose(out_file);
        return -1;
    }

    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[EVP_CIPHER_block_size(EVP_aes_256_cbc()) + BUFFER_SIZE];
    int bytes_read, bytes_written;

    while ((bytes_read = fread(in_buffer, 1, BUFFER_SIZE, in_file)) > 0) {
        if (EVP_DecryptUpdate(cipher_ctx, out_buffer, &bytes_written, in_buffer, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_file);
            fclose(out_file);
            return -1;
        }
        fwrite(out_buffer, 1, bytes_written, out_file);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buffer, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_file);
        fclose(out_file);
        return -1;
    }
    fwrite(out_buffer, 1, bytes_written, out_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_file);
    fclose(out_file);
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
    DIR *dir = opendir(dir_path);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char src_fullpath[1024];
    char dst_fullpath[1024];

    while ((dir_entry = readdir(dir)) != NULL) {
        // Processa solo file regolari.
        if (dir_entry->d_type == DT_REG) {
            snprintf(src_fullpath, sizeof(src_fullpath), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(op, "enc") == 0) {
                snprintf(dst_fullpath, sizeof(dst_fullpath), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", src_fullpath);
                if (encrypt_file(src_fullpath, dst_fullpath, pass) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", src_fullpath);
                }
            } else if (strcmp(op, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                base_name[sizeof(base_name)-1] = '\0';
                // Backward search for the last dot (equivalent to strrchr)
                char *ext_ptr = NULL;
                int len = (int)strlen(base_name);
                for (int i = len - 1; i >= 0; i--) {
                    if (base_name[i] == '.') {
                        ext_ptr = &base_name[i];
                        break;
                    }
                }
                if (ext_ptr && strcmp(ext_ptr, ".enc") == 0) {
                    *ext_ptr = '\0';
                }
                snprintf(dst_fullpath, sizeof(dst_fullpath), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", src_fullpath);
                if (decrypt_file(src_fullpath, dst_fullpath, pass) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", src_fullpath);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op);
                closedir(dir);
                return 1;
            }
        }
    }
    closedir(dir);
    return 0;
}