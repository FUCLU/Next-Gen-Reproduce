#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

static inline FILE *open_file_or_perror(const char *filename, const char *mode, const char *errmsg) {
    FILE *f = fopen(filename, mode);
    if (!f) {
        perror(errmsg);
    }
    return f;
}

static inline int derive_key_iv(const unsigned char *salt, const char *password,
                                unsigned char *key, unsigned char *iv) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static inline EVP_CIPHER_CTX *create_cipher_ctx(void) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
    }
    return ctx;
}

static inline int write_salted_header(FILE *fout, const unsigned char *salt) {
    if (fwrite("Salted__", 1, 8, fout) != 8 || fwrite(salt, 1, 8, fout) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static inline int read_salted_header(FILE *fin, unsigned char *salt) {
    char header[8];
    if (fread(header, 1, 8, fin) != 8) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt, 1, 8, fin) != 8) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static inline int crypt_stream(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                               int (*update)(EVP_CIPHER_CTX *, unsigned char *, int *, const unsigned char *, int),
                               int (*final)(EVP_CIPHER_CTX *, unsigned char *, int *),
                               const char *update_err, const char *final_err) {
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (update(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "%s\n", update_err);
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (final(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "%s\n", final_err);
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);
    return 0;
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = open_file_or_perror(in_filename, "rb", "Errore apertura file in lettura");
    if (!fin) {
        return -1;
    }
    FILE *fout = open_file_or_perror(out_filename, "wb", "Errore apertura file in scrittura");
    if (!fout) {
        fclose(fin);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (write_salted_header(fout, salt) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (derive_key_iv(salt, password, key, iv) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = create_cipher_ctx();
    if (!ctx) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (crypt_stream(ctx, fin, fout, EVP_EncryptUpdate, EVP_EncryptFinal_ex,
                     "Errore durante aggiornamento crittografia",
                     "Errore finale di crittografia") != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = open_file_or_perror(in_filename, "rb", "Errore apertura file in lettura");
    if (!fin) {
        return -1;
    }
    FILE *fout = open_file_or_perror(out_filename, "wb", "Errore apertura file in scrittura");
    if (!fout) {
        fclose(fin);
        return -1;
    }

    unsigned char salt[8];
    if (read_salted_header(fin, salt) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (derive_key_iv(salt, password, key, iv) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = create_cipher_ctx();
    if (!ctx) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (crypt_stream(ctx, fin, fout, EVP_DecryptUpdate, EVP_DecryptFinal_ex,
                     "Errore durante la decifratura",
                     "Errore finale di decifratura. Verifica la password o il file.") != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

enum { OP_ENC = 0, OP_DEC = 1, OP_INVALID = -1 };

static inline int op_code(const char *op) {
    if (strcmp(op, "enc") == 0) return OP_ENC;
    if (strcmp(op, "dec") == 0) return OP_DEC;
    return OP_INVALID;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folder = argv[2];
    const char *password = argv[3];
    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type != DT_REG) {
            continue;
        }
        snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

        switch (op_code(operation)) {
            case OP_DEC: {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                printf("Decifratura del file: %s\n", input_path);
                if (decrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                }
                break;
            }
            case OP_ENC: {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
                break;
            }
            default:
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir);
                return 1;
        }
    }
    closedir(dir);
    return 0;
}