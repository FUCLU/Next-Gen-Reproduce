#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define CHUNK_SIZE 1024

static int open_input_output(const char *src_name, const char *dst_name, FILE **src_fp, FILE **dst_fp) {
    *src_fp = fopen(src_name, "rb");
    if (!*src_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    *dst_fp = fopen(dst_name, "wb");
    if (!*dst_fp) {
        perror("Errore apertura file in scrittura");
        fclose(*src_fp);
        *src_fp = NULL;
        return -1;
    }
    return 0;
}

static int make_key_iv(const unsigned char *salt_bytes, const char *pass, unsigned char *key, unsigned char *iv) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)pass, strlen(pass), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int setup_cipher(EVP_CIPHER_CTX **ctx, int encrypting, const unsigned char *key, const unsigned char *iv) {
    *ctx = EVP_CIPHER_CTX_new();
    if (!*ctx) {
        perror("Errore creazione contesto");
        return -1;
    }
    if (encrypting) {
        if (EVP_EncryptInit_ex(*ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
            fprintf(stderr, "Errore inizializzazione crittografia\n");
            EVP_CIPHER_CTX_free(*ctx);
            *ctx = NULL;
            return -1;
        }
    } else {
        if (EVP_DecryptInit_ex(*ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
            fprintf(stderr, "Errore inizializzazione decifratura\n");
            EVP_CIPHER_CTX_free(*ctx);
            *ctx = NULL;
            return -1;
        }
    }
    return 0;
}

static int write_salted_header(FILE *dst_fp, const unsigned char *salt_bytes) {
    if (fwrite("Salted__", 1, 8, dst_fp) != 8 || fwrite(salt_bytes, 1, 8, dst_fp) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static int read_salted_header(FILE *src_fp, unsigned char *salt_bytes) {
    char hdr[8];
    if (fread(hdr, 1, 8, src_fp) != 8) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(hdr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt_bytes, 1, 8, src_fp) != 8) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static int encrypt_payload(FILE *src_fp, FILE *dst_fp, EVP_CIPHER_CTX *ctx) {
    unsigned char inbuf[CHUNK_SIZE];
    unsigned char outbuf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int nread, nwritten;
    do {
        nread = fread(inbuf, 1, CHUNK_SIZE, src_fp);
        if (nread > 0) {
            if (EVP_EncryptUpdate(ctx, outbuf, &nwritten, inbuf, nread) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                return -1;
            }
            fwrite(outbuf, 1, nwritten, dst_fp);
        }
    } while (nread > 0);

    if (EVP_EncryptFinal_ex(ctx, outbuf, &nwritten) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(outbuf, 1, nwritten, dst_fp);
    return 0;
}

static int decrypt_payload(FILE *src_fp, FILE *dst_fp, EVP_CIPHER_CTX *ctx) {
    unsigned char inbuf[CHUNK_SIZE];
    unsigned char outbuf[CHUNK_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int nread, nwritten;
    do {
        nread = fread(inbuf, 1, CHUNK_SIZE, src_fp);
        if (nread > 0) {
            if (EVP_DecryptUpdate(ctx, outbuf, &nwritten, inbuf, nread) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                return -1;
            }
            fwrite(outbuf, 1, nwritten, dst_fp);
        }
    } while (nread > 0);

    if (EVP_DecryptFinal_ex(ctx, outbuf, &nwritten) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(outbuf, 1, nwritten, dst_fp);
    return 0;
}

static int encrypt_one(const char *src_path, const char *dst_path, const char *passphrase) {
    FILE *src_fp = NULL, *dst_fp = NULL;
    if (open_input_output(src_path, dst_path, &src_fp, &dst_fp) != 0) {
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (write_salted_header(dst_fp, salt_bytes) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char cipher_key[32], init_vec[16];
    if (make_key_iv(salt_bytes, passphrase, cipher_key, init_vec) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = NULL;
    if (setup_cipher(&cipher_ctx, 1, cipher_key, init_vec) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (encrypt_payload(src_fp, dst_fp, cipher_ctx) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

static int decrypt_one(const char *src_path, const char *dst_path, const char *passphrase) {
    FILE *src_fp = NULL, *dst_fp = NULL;
    if (open_input_output(src_path, dst_path, &src_fp, &dst_fp) != 0) {
        return -1;
    }

    unsigned char salt_bytes[8];
    if (read_salted_header(src_fp, salt_bytes) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    unsigned char cipher_key[32], init_vec[16];
    if (make_key_iv(salt_bytes, passphrase, cipher_key, init_vec) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = NULL;
    if (setup_cipher(&cipher_ctx, 0, cipher_key, init_vec) != 0) {
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    if (decrypt_payload(src_fp, dst_fp, cipher_ctx) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_fp);
        fclose(dst_fp);
        return -1;
    }

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_fp);
    fclose(dst_fp);
    return 0;
}

static int process_directory(DIR *dir_handle, const char *action, const char *dir_path, const char *passphrase) {
    struct dirent *entry = readdir(dir_handle);
    if (entry == NULL) {
        return 0;
    }

    if (entry->d_type == DT_REG) {
        char input_path[1024];
        char output_path[1024];
        snprintf(input_path, sizeof(input_path), "%s/%s", dir_path, entry->d_name);

        if (strcmp(action, "enc") == 0) {
            snprintf(output_path, sizeof(output_path), "%s/%s.enc", dir_path, entry->d_name);
            printf("Cifratura del file: %s\n", input_path);
            if (encrypt_one(input_path, output_path, passphrase) != 0) {
                fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
            }
        } else if (strcmp(action, "dec") == 0) {
            char base_name[512];
            strncpy(base_name, entry->d_name, sizeof(base_name));
            base_name[sizeof(base_name)-1] = '\0';
            char *dot_pos = strrchr(base_name, '.');
            if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                *dot_pos = '\0';
            }
            snprintf(output_path, sizeof(output_path), "%s/%s.dec", dir_path, base_name);
            printf("Decifratura del file: %s\n", input_path);
            if (decrypt_one(input_path, output_path, passphrase) != 0) {
                fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
            }
        } else {
            printf("Operazione non riconosciuta: %s\n", action);
            return 1;
        }
    }

    return process_directory(dir_handle, action, dir_path, passphrase);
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

    int status = process_directory(dir_handle, action, dir_path, passphrase);
    closedir(dir_handle);
    return status;
}