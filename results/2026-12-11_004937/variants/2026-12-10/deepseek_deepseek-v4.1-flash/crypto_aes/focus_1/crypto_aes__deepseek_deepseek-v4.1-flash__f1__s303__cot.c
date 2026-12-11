#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int crypt_encrypt_stream(const char *src_path, const char *dst_path, const char *pass_text) {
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

    unsigned char key_material[32], iv_material[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass_text, strlen(pass_text), 1, key_material, iv_material)) {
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_material, iv_material) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long chunk_len;
    int evp_out_len;

    do {
        chunk_len = (long)fread(inbuf, 1, BUFFER_SIZE, in_stream);
        if (chunk_len <= 0) {
            break;
        }
        if (EVP_EncryptUpdate(cipher_ctx, outbuf, &evp_out_len, inbuf, (int)chunk_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_stream);
            fclose(out_stream);
            return -1;
        }
        fwrite(outbuf, 1, (size_t)evp_out_len, out_stream);
    } while (1);

    if (EVP_EncryptFinal_ex(cipher_ctx, outbuf, &evp_out_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    fwrite(outbuf, 1, (size_t)evp_out_len, out_stream);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_stream);
    fclose(out_stream);
    return 0;
}

int crypt_decrypt_stream(const char *src_path, const char *dst_path, const char *pass_text) {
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

    char magic_buf[8];
    if (fread(magic_buf, 1, 8, in_stream) != 8) {
        perror("Errore lettura header");
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    if (strncmp(magic_buf, "Salted__", 8) != 0) {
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

    unsigned char key_material[32], iv_material[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass_text, strlen(pass_text), 1, key_material, iv_material)) {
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_material, iv_material) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long chunk_len;
    int evp_out_len;

    do {
        chunk_len = (long)fread(inbuf, 1, BUFFER_SIZE, in_stream);
        if (chunk_len <= 0) {
            break;
        }
        if (EVP_DecryptUpdate(cipher_ctx, outbuf, &evp_out_len, inbuf, (int)chunk_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_stream);
            fclose(out_stream);
            return -1;
        }
        fwrite(outbuf, 1, (size_t)evp_out_len, out_stream);
    } while (1);

    if (EVP_DecryptFinal_ex(cipher_ctx, outbuf, &evp_out_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_stream);
        fclose(out_stream);
        return -1;
    }
    fwrite(outbuf, 1, (size_t)evp_out_len, out_stream);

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
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char src_buffer[1024];
    char dst_buffer[1024];

    do {
        dir_entry = readdir(dir_stream);
        if (dir_entry == NULL) {
            break;
        }

        /* Processa solo file regolari. */
        if (dir_entry->d_type == DT_REG) {
            snprintf(src_buffer, sizeof(src_buffer), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(op_name, "enc") == 0) {
                snprintf(dst_buffer, sizeof(dst_buffer), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", src_buffer);
                if (crypt_encrypt_stream(src_buffer, dst_buffer, pass_phrase) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", src_buffer);
                }
            } else if (strcmp(op_name, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                base_name[sizeof(base_name)-1] = '\0';
                char *dot_pos = strrchr(base_name, '.');
                if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                    *dot_pos = '\0';
                }
                snprintf(dst_buffer, sizeof(dst_buffer), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", src_buffer);
                if (crypt_decrypt_stream(src_buffer, dst_buffer, pass_phrase) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", src_buffer);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op_name);
                closedir(dir_stream);
                return 1;
            }
        }
    } while (1);

    closedir(dir_stream);
    return 0;
}