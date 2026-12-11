#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024
#define MAX_RECURSION_DEPTH 128

static int write_salted_header(FILE *fout, const unsigned char salt[8]) {
    if (fwrite("Salted__", 1, 8, fout) != 8 || fwrite(salt, 1, 8, fout) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static int read_salted_header(FILE *fin, unsigned char salt[8]) {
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

static int derive_key_iv(const char *password, const unsigned char salt[8],
                         unsigned char key[32], unsigned char iv[16]) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char *)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int encrypt_chunks_iterative(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout) {
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return 0;
}

static int encrypt_chunks_recursive(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout, int depth) {
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    if (depth >= MAX_RECURSION_DEPTH) {
        return encrypt_chunks_iterative(ctx, fin, fout);
    }

    inlen = fread(inbuf, 1, BUFFER_SIZE, fin);
    if (inlen <= 0) {
        if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
            fprintf(stderr, "Errore finale di crittografia\n");
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
        return 0;
    }

    if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante aggiornamento crittografia\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return encrypt_chunks_recursive(ctx, fin, fout, depth + 1);
}

static int decrypt_chunks_iterative(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout) {
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    while ((inlen = fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
    }

    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return 0;
}

static int decrypt_chunks_recursive(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout, int depth) {
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;

    if (depth >= MAX_RECURSION_DEPTH) {
        return decrypt_chunks_iterative(ctx, fin, fout);
    }

    inlen = fread(inbuf, 1, BUFFER_SIZE, fin);
    if (inlen <= 0) {
        if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
            fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
            return -1;
        }
        fwrite(outbuf, 1, outlen, fout);
        return 0;
    }

    if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante la decifratura\n");
        return -1;
    }
    fwrite(outbuf, 1, outlen, fout);

    return decrypt_chunks_recursive(ctx, fin, fout, depth + 1);
}

static int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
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

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    int result = encrypt_chunks_recursive(ctx, fin, fout, 0);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return result;
}

static int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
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
    if (read_salted_header(fin, salt) != 0) {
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

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    int result = decrypt_chunks_recursive(ctx, fin, fout, 0);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return result;
}

static int process_entry_enc(const char *folder, const char *name, const char *password) {
    char input_path[1024];
    char output_path[1024];

    snprintf(input_path, sizeof(input_path), "%s/%s", folder, name);
    snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, name);

    printf("Cifratura del file: %s\n", input_path);
    if (encrypt_file(input_path, output_path, password) != 0) {
        fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
    }

    return 0;
}

static int process_entry_dec(const char *folder, const char *name, const char *password) {
    char input_path[1024];
    char output_path[1024];
    char filename[512];

    snprintf(input_path, sizeof(input_path), "%s/%s", folder, name);

    strncpy(filename, name, sizeof(filename));
    filename[sizeof(filename) - 1] = '\0';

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
}

static int process_entry(const char *operation, const char *folder,
                         const char *name, const char *password) {
    if (strcmp(operation, "enc") == 0) {
        return process_entry_enc(folder, name, password);
    } else if (strcmp(operation, "dec") == 0) {
        return process_entry_dec(folder, name, password);
    } else {
        printf("Operazione non riconosciuta: %s\n", operation);
        return -1;
    }
}

static int process_directory_entries_iterative(DIR *dir, const char *operation,
                                               const char *folder, const char *password) {
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            int result = process_entry(operation, folder, entry->d_name, password);
            if (result != 0) {
                return result;
            }
        }
    }

    return 0;
}

static int process_directory_entries(DIR *dir, const char *operation,
                                     const char *folder, const char *password,
                                     int depth) {
    struct dirent *entry;

    if (depth >= MAX_RECURSION_DEPTH) {
        return process_directory_entries_iterative(dir, operation, folder, password);
    }

    entry = readdir(dir);
    if (!entry) {
        return 0;
    }

    if (entry->d_type == DT_REG) {
        int result = process_entry(operation, folder, entry->d_name, password);
        if (result != 0) {
            return result;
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

    int result = process_directory_entries(dir, operation, folder, password, 0);

    closedir(dir);
    return result < 0 ? 1 : 0;
}