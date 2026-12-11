#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

/* Operation codes for the directory-processing switch. */
enum {
    OP_UNKNOWN = 0,
    OP_ENCRYPT = 1,
    OP_DECRYPT = 2
};

/* Status codes for reading the "Salted__" header and salt. */
enum {
    HDR_OK = 0,
    HDR_READ_ERROR = 1,
    HDR_MAGIC_ERROR = 2,
    HDR_SALT_ERROR = 3
};

static inline int operation_code(const char *op) {
    if (strcmp(op, "enc") == 0) {
        return OP_ENCRYPT;
    }
    if (strcmp(op, "dec") == 0) {
        return OP_DECRYPT;
    }
    return OP_UNKNOWN;
}

static inline int is_regular_file(const struct dirent *e) {
    return e->d_type == DT_REG;
}

static inline int derive_key_iv(const char *password,
                                const unsigned char salt[8],
                                unsigned char key[32],
                                unsigned char iv[16]) {
    return EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                          (const unsigned char *)password, strlen(password), 1,
                          key, iv);
}

static inline void strip_enc_suffix(char *name) {
    char *dot = strrchr(name, '.');
    if (dot != NULL && strcmp(dot, ".enc") == 0) {
        *dot = '\0';
    }
}

static inline int write_salted_header(FILE *fout, const unsigned char salt[8]) {
    if (fwrite("Salted__", 1, 8, fout) != 8) {
        return -1;
    }
    if (fwrite(salt, 1, 8, fout) != 8) {
        return -1;
    }
    return 0;
}

static inline int read_salted_header(FILE *fin, char header[8],
                                     unsigned char salt[8]) {
    if (fread(header, 1, 8, fin) != 8) {
        return HDR_READ_ERROR;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        return HDR_MAGIC_ERROR;
    }
    if (fread(salt, 1, 8, fin) != 8) {
        return HDR_SALT_ERROR;
    }
    return HDR_OK;
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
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
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!derive_key_iv(password, salt, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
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

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return -1;
    }

    char header[8];
    unsigned char salt[8];
    int hdr_status = read_salted_header(fin, header, salt);
    if (hdr_status != HDR_OK) {
        switch (hdr_status) {
        case HDR_READ_ERROR:
            perror("Errore lettura header");
            break;
        case HDR_MAGIC_ERROR:
            fprintf(stderr, "Formato file non valido (header mancante)\n");
            break;
        case HDR_SALT_ERROR:
            perror("Errore lettura salt");
            break;
        default:
            break;
        }
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!derive_key_iv(password, salt, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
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

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(ctx);
            fclose(fin);
            fclose(fout);
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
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
        if (is_regular_file(entry)) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            switch (operation_code(operation)) {
            case OP_DECRYPT:
                {
                    char filename[512];
                    strncpy(filename, entry->d_name, sizeof(filename));
                    filename[sizeof(filename)-1] = '\0';
                    strip_enc_suffix(filename);
                    snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                    printf("Decifratura del file: %s\n", input_path);
                    if (decrypt_file(input_path, output_path, password) != 0) {
                        fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                    }
                }
                break;

            case OP_ENCRYPT:
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
                break;

            default:
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir);
                return 1;
            }
        }
    }
    closedir(dir);
    return 0;
}