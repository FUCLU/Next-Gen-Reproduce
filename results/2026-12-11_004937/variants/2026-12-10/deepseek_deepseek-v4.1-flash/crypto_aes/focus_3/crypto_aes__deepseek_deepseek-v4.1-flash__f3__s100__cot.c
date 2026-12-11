#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024
#define MAX_RECURSION_DEPTH 16

static int open_files(const char *in_filename, const char *out_filename, FILE **fin, FILE **fout) {
    *fin = fopen(in_filename, "rb");
    if (!*fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    *fout = fopen(out_filename, "wb");
    if (!*fout) {
        perror("Errore apertura file in scrittura");
        fclose(*fin);
        return -1;
    }
    return 0;
}

static int generate_salt(unsigned char *salt) {
    if (!RAND_bytes(salt, 8)) {
        perror("Errore generazione salt");
        return -1;
    }
    return 0;
}

static int write_header(FILE *fout, const unsigned char *salt) {
    if (fwrite("Salted__", 1, 8, fout) != 8 || fwrite(salt, 1, 8, fout) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static int derive_key_iv(const char *password, const unsigned char *salt,
                         unsigned char *key, unsigned char *iv) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int init_encrypt(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv) {
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        return -1;
    }
    return 0;
}

static int finalize_encrypt(EVP_CIPHER_CTX *ctx, FILE *fout, unsigned char *outbuf) {
    int outlen;
    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);
    return 0;
}

static int encrypt_stream(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                          unsigned char *inbuf, unsigned char *outbuf,
                          int depth) {
    if (depth >= MAX_RECURSION_DEPTH) {
        int inlen, outlen;
        while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
            if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                return -1;
            }
            fwrite(outbuf, 1, outlen, fout);
        }
        return 0;
    }

    int inlen = fread(inbuf, 1, BUFFER_SIZE, fin);
    if (inlen <= 0) {
        return 0;
    }

    int outlen;
    if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante aggiornamento crittografia\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return encrypt_stream(ctx, fin, fout, inbuf, outbuf, depth + 1);
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = NULL;
    FILE *fout = NULL;
    if (open_files(in_filename, out_filename, &fin, &fout) != 0) {
        return -1;
    }

    unsigned char salt[8];
    if (generate_salt(salt) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (write_header(fout, salt) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (derive_key_iv(password, salt, key, iv) != 0) {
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

    if (init_encrypt(ctx, key, iv) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];

    if (encrypt_stream(ctx, fin, fout, inbuf, outbuf, 0) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (finalize_encrypt(ctx, fout, outbuf) != 0) {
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

static int init_decrypt(EVP_CIPHER_CTX *ctx, const unsigned char *key, const unsigned char *iv) {
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        return -1;
    }
    return 0;
}

static int finalize_decrypt(EVP_CIPHER_CTX *ctx, FILE *fout, unsigned char *outbuf) {
    int outlen;
    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);
    return 0;
}

static int decrypt_stream(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                          unsigned char *inbuf, unsigned char *outbuf,
                          int depth) {
    if (depth >= MAX_RECURSION_DEPTH) {
        int inlen, outlen;
        while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
            if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                return -1;
            }
            fwrite(outbuf, 1, outlen, fout);
        }
        return 0;
    }

    int inlen = fread(inbuf, 1, BUFFER_SIZE, fin);
    if (inlen <= 0) {
        return 0;
    }

    int outlen;
    if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante la decifratura\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return decrypt_stream(ctx, fin, fout, inbuf, outbuf, depth + 1);
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin = NULL;
    FILE *fout = NULL;
    if (open_files(in_filename, out_filename, &fin, &fout) != 0) {
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, fin) != 8) {
        perror("Errore lettura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, 8, fin) != 8) {
        perror("Errore lettura salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (derive_key_iv(password, salt, key, iv) != 0) {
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

    if (init_decrypt(ctx, key, iv) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];

    if (decrypt_stream(ctx, fin, fout, inbuf, outbuf, 0) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (finalize_decrypt(ctx, fout, outbuf) != 0) {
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

static int process_regular_file(const struct dirent *entry, const char *operation,
                                const char *folder, const char *password) {
    char input_path[1024];
    char output_path[1024];
    snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

    if (strcmp(operation, "enc") == 0) {
        snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
        return 0;
    } else if (strcmp(operation, "dec") == 0) {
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
        return 0;
    } else {
        printf("Operazione non riconosciuta: %s\n", operation);
        return -1;
    }
}

static int process_directory_entries(DIR *dir, const char *operation,
                                     const char *folder, const char *password,
                                     int depth) {
    if (depth >= MAX_RECURSION_DEPTH) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_type == DT_REG) {
                int res = process_regular_file(entry, operation, folder, password);
                if (res == -1) {
                    return -1;
                }
            }
        }
        return 0;
    }

    struct dirent *entry = readdir(dir);
    if (entry == NULL) {
        return 0;
    }

    if (entry->d_type == DT_REG) {
        int res = process_regular_file(entry, operation, folder, password);
        if (res == -1) {
            return -1;
        }
    }

    return process_directory_entries(dir, operation, folder, password, depth + 1);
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

    int res = process_directory_entries(dir, operation, folder, password, 0);
    closedir(dir);

    if (res == -1) {
        return 1;
    }
    return 0;
}