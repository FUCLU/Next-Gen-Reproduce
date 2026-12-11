#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define CHUNK_SIZE 1024

int encrypt_file(const char *src_path, const char *dst_path, const char *passphrase) {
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

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, out_fp) != 8 || fwrite(salt_bytes, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    // Zero arrays backward (different math, backward iteration)
    for (size_t i = sizeof(key_bytes); i > 0; i = i - 1) {
        key_bytes[i - 1] = 0;
    }
    for (size_t i = sizeof(iv_bytes); i > 0; i = i - 1) {
        iv_bytes[i - 1] = 0;
    }

    size_t pass_len[1];
    pass_len[0] = strlen(passphrase);
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, pass_len[0], 1, key_bytes, iv_bytes)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char in_buf[CHUNK_SIZE];
    unsigned char out_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len[1];
    int out_len[1];

    do {
        in_len[0] = fread(in_buf, 1, CHUNK_SIZE, in_fp);
        if (in_len[0] > 0) {
            if (EVP_EncryptUpdate(cipher_ctx, out_buf, out_len, in_buf, in_len[0]) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(in_fp);
                fclose(out_fp);
                return -1;
            }
            fwrite(out_buf, 1, out_len[0], out_fp);
        }
    } while (in_len[0] > 0);

    if (EVP_EncryptFinal_ex(cipher_ctx, out_buf, out_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len[0], out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

int decrypt_file(const char *src_path, const char *dst_path, const char *passphrase) {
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

    unsigned char key_bytes[32], iv_bytes[16];
    for (size_t i = sizeof(key_bytes); i > 0; i = i - 1) {
        key_bytes[i - 1] = 0;
    }
    for (size_t i = sizeof(iv_bytes); i > 0; i = i - 1) {
        iv_bytes[i - 1] = 0;
    }

    size_t pass_len[1];
    pass_len[0] = strlen(passphrase);
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, pass_len[0], 1, key_bytes, iv_bytes)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_bytes, iv_bytes) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char in_buf[CHUNK_SIZE];
    unsigned char out_buf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int in_len[1];
    int out_len[1];

    do {
        in_len[0] = fread(in_buf, 1, CHUNK_SIZE, in_fp);
        if (in_len[0] > 0) {
            if (EVP_DecryptUpdate(cipher_ctx, out_buf, out_len, in_buf, in_len[0]) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                EVP_CIPHER_CTX_free(cipher_ctx);
                fclose(in_fp);
                fclose(out_fp);
                return -1;
            }
            fwrite(out_buf, 1, out_len[0], out_fp);
        }
    } while (in_len[0] > 0);

    if (EVP_DecryptFinal_ex(cipher_ctx, out_buf, out_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(out_buf, 1, out_len[0], out_fp);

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
    const char *passphrase = argv[3];
    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char **entries = NULL;
    size_t entry_count = 0;
    size_t entry_cap = 0;

    while ((dir_entry = readdir(dirp)) != NULL) {
        if (dir_entry->d_type == DT_REG) {
            if (entry_count >= entry_cap) {
                size_t new_cap = (entry_cap == 0) ? 16 : entry_cap * 2;
                char **new_entries = realloc(entries, new_cap * sizeof(char*));
                if (!new_entries) {
                    perror("Errore allocazione memoria");
                    for (size_t i = 0; i < entry_count; i = i + 1) {
                        free(entries[i]);
                    }
                    free(entries);
                    closedir(dirp);
                    return 1;
                }
                entries = new_entries;
                entry_cap = new_cap;
            }
            entries[entry_count] = strdup(dir_entry->d_name);
            if (!entries[entry_count]) {
                perror("Errore allocazione memoria");
                for (size_t i = 0; i < entry_count; i = i + 1) {
                    free(entries[i]);
                }
                free(entries);
                closedir(dirp);
                return 1;
            }
            entry_count = entry_count + 1;
        }
    }
    closedir(dirp);

    char **ordered = malloc(entry_count * sizeof(char*));
    if (!ordered && entry_count > 0) {
        perror("Errore allocazione memoria");
        for (size_t i = 0; i < entry_count; i = i + 1) {
            free(entries[i]);
        }
        free(entries);
        return 1;
    }

    // Backward iteration to copy entries into ordered array (preserves order)
    for (size_t i = entry_count; i > 0; i = i - 1) {
        ordered[i - 1] = entries[i - 1];
    }
    free(entries); // free the array of pointers, strings are now owned by ordered

    for (size_t i = 0; i < entry_count; i = i + 1) {
        const char *name = ordered[i];
        char src_file[1024];
        char dst_file[1024];

        snprintf(src_file, sizeof(src_file), "%s/%s", dir_path, name);

        if (strcmp(op, "enc") == 0) {
            snprintf(dst_file, sizeof(dst_file), "%s/%s.enc", dir_path, name);
            printf("Cifratura del file: %s\n", src_file);
            if (encrypt_file(src_file, dst_file, passphrase) != 0) {
                fprintf(stderr, "Errore durante la cifratura di %s\n", src_file);
            }
        } else if (strcmp(op, "dec") == 0) {
            char base_name[512];
            strncpy(base_name, name, sizeof(base_name));
            base_name[sizeof(base_name)-1] = '\0';
            char *ext_pos = strrchr(base_name, '.');
            if (ext_pos && strcmp(ext_pos, ".enc") == 0) {
                *ext_pos = '\0';
            }
            snprintf(dst_file, sizeof(dst_file), "%s/%s.dec", dir_path, base_name);
            printf("Decifratura del file: %s\n", src_file);
            if (decrypt_file(src_file, dst_file, passphrase) != 0) {
                fprintf(stderr, "Errore durante la decifratura di %s\n", src_file);
            }
        } else {
            printf("Operazione non riconosciuta: %s\n", op);
            for (size_t j = 0; j < entry_count; j = j + 1) {
                free(ordered[j]);
            }
            free(ordered);
            return 1;
        }
    }

    for (size_t i = 0; i < entry_count; i = i + 1) {
        free(ordered[i]);
    }
    free(ordered);

    return 0;
}