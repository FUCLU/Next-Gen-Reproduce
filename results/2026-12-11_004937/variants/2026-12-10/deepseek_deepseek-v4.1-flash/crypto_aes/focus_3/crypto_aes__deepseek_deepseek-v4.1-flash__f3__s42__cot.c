#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024
#define SALT_LEN 8
#define KEY_LEN 32
#define IV_LEN 16
#define MAGIC_HEADER "Salted__"
#define MAX_RECURSION_DEPTH 1024

/* ================================================================== */
/* Low-level helpers                                                  */
/* ================================================================== */

static int generate_salt(unsigned char *salt)
{
    return RAND_bytes(salt, SALT_LEN) ? 0 : -1;
}

static int write_salted_header(FILE *fout, const unsigned char *salt)
{
    if (fwrite(MAGIC_HEADER, 1, 8, fout) != 8) {
        return -1;
    }
    if (fwrite(salt, 1, SALT_LEN, fout) != SALT_LEN) {
        return -1;
    }
    return 0;
}

static int read_salted_header(FILE *fin, unsigned char *salt)
{
    char header[8];

    if (fread(header, 1, 8, fin) != 8) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(header, MAGIC_HEADER, 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt, 1, SALT_LEN, fin) != SALT_LEN) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static int derive_key_iv(const unsigned char *salt, const char *password,
                         unsigned char *key, unsigned char *iv)
{
    return EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                          (unsigned char *)password, strlen(password), 1,
                          key, iv) ? 0 : -1;
}

/* ================================================================== */
/* Bounded-recursive chunk pumps                                      */
/* ================================================================== */

static int pump_encrypt_chunks_iterative(EVP_CIPHER_CTX *ctx, FILE *fin,
                                         FILE *fout, unsigned char *inbuf,
                                         unsigned char *outbuf)
{
    int inlen;
    int outlen;

    while ((inlen = (int)fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            return -1;
        }
        (void)fwrite(outbuf, 1, (size_t)outlen, fout);
    }
    return 0;
}

static int pump_encrypt_chunks(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                               unsigned char *inbuf, unsigned char *outbuf,
                               int depth)
{
    int inlen;
    int outlen;

    /* Explicit base case: recursion bound reached, hand off to iterative tail. */
    if (depth >= MAX_RECURSION_DEPTH) {
        return pump_encrypt_chunks_iterative(ctx, fin, fout, inbuf, outbuf);
    }

    inlen = (int)fread(inbuf, 1, BUFFER_SIZE, fin);
    /* Explicit base case: end of input stream. */
    if (inlen <= 0) {
        return 0;
    }

    if (EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante aggiornamento crittografia\n");
        return -1;
    }
    (void)fwrite(outbuf, 1, (size_t)outlen, fout);

    return pump_encrypt_chunks(ctx, fin, fout, inbuf, outbuf, depth + 1);
}

static int pump_decrypt_chunks_iterative(EVP_CIPHER_CTX *ctx, FILE *fin,
                                         FILE *fout, unsigned char *inbuf,
                                         unsigned char *outbuf)
{
    int inlen;
    int outlen;

    while ((inlen = (int)fread(inbuf, 1, BUFFER_SIZE, fin)) > 0) {
        if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            return -1;
        }
        (void)fwrite(outbuf, 1, (size_t)outlen, fout);
    }
    return 0;
}

static int pump_decrypt_chunks(EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                               unsigned char *inbuf, unsigned char *outbuf,
                               int depth)
{
    int inlen;
    int outlen;

    /* Explicit base case: recursion bound reached, hand off to iterative tail. */
    if (depth >= MAX_RECURSION_DEPTH) {
        return pump_decrypt_chunks_iterative(ctx, fin, fout, inbuf, outbuf);
    }

    inlen = (int)fread(inbuf, 1, BUFFER_SIZE, fin);
    /* Explicit base case: end of input stream. */
    if (inlen <= 0) {
        return 0;
    }

    if (EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen) != 1) {
        fprintf(stderr, "Errore durante la decifratura\n");
        return -1;
    }
    (void)fwrite(outbuf, 1, (size_t)outlen, fout);

    return pump_decrypt_chunks(ctx, fin, fout, inbuf, outbuf, depth + 1);
}

/* ================================================================== */
/* File-level encryption / decryption                                 */
/* ================================================================== */

int encrypt_file(const char *in_filename, const char *out_filename,
                 const char *password)
{
    FILE *fin;
    FILE *fout;
    unsigned char salt[SALT_LEN];
    unsigned char key[KEY_LEN];
    unsigned char iv[IV_LEN];
    EVP_CIPHER_CTX *ctx;
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int outlen;

    fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }

    fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return -1;
    }

    if (generate_salt(salt) != 0) {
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

    if (derive_key_iv(salt, password, key, iv) != 0) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    ctx = EVP_CIPHER_CTX_new();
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

    if (pump_encrypt_chunks(ctx, fin, fout, inbuf, outbuf, 0) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_EncryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    (void)fwrite(outbuf, 1, (size_t)outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename,
                 const char *password)
{
    FILE *fin;
    FILE *fout;
    unsigned char salt[SALT_LEN];
    unsigned char key[KEY_LEN];
    unsigned char iv[IV_LEN];
    EVP_CIPHER_CTX *ctx;
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int outlen;

    fin = fopen(in_filename, "rb");
    if (!fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }

    fout = fopen(out_filename, "wb");
    if (!fout) {
        perror("Errore apertura file in scrittura");
        fclose(fin);
        return -1;
    }

    if (read_salted_header(fin, salt) != 0) {
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (derive_key_iv(salt, password, key, iv) != 0) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    ctx = EVP_CIPHER_CTX_new();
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

    if (pump_decrypt_chunks(ctx, fin, fout, inbuf, outbuf, 0) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (EVP_DecryptFinal_ex(ctx, outbuf, &outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(fin);
        fclose(fout);
        return -1;
    }
    (void)fwrite(outbuf, 1, (size_t)outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

/* ================================================================== */
/* Directory traversal                                                */
/* ================================================================== */

/* Returns 0 to continue traversal, 1 if an unrecognized operation was seen. */
static int handle_regular_entry(const char *operation, const char *folder,
                                const char *password, const char *name)
{
    char input_path[1024];
    char output_path[1024];

    snprintf(input_path, sizeof(input_path), "%s/%s", folder, name);

    if (strcmp(operation, "enc") == 0) {
        snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, name);
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
        return 0;
    }

    if (strcmp(operation, "dec") == 0) {
        char filename[512];
        char *dot;

        strncpy(filename, name, sizeof(filename));
        filename[sizeof(filename) - 1] = '\0';
        dot = strrchr(filename, '.');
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

    printf("Operazione non riconosciuta: %s\n", operation);
    return 1;
}

static int traverse_directory_iterative(DIR *dir, const char *operation,
                                        const char *folder,
                                        const char *password)
{
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG) {
            if (handle_regular_entry(operation, folder, password,
                                     entry->d_name) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

static int traverse_directory(DIR *dir, const char *operation,
                              const char *folder, const char *password,
                              int depth)
{
    struct dirent *entry;

    /* Explicit base case: recursion bound reached, hand off to iterative tail. */
    if (depth >= MAX_RECURSION_DEPTH) {
        return traverse_directory_iterative(dir, operation, folder, password);
    }

    entry = readdir(dir);
    /* Explicit base case: end of directory stream. */
    if (entry == NULL) {
        return 0;
    }

    if (entry->d_type == DT_REG) {
        if (handle_regular_entry(operation, folder, password,
                                 entry->d_name) != 0) {
            return 1;
        }
    }

    return traverse_directory(dir, operation, folder, password, depth + 1);
}

/* ================================================================== */
/* Entry point                                                        */
/* ================================================================== */

int main(int argc, char *argv[])
{
    const char *operation;
    const char *folder;
    const char *password;
    DIR *dir;
    int status;

    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    operation = argv[1];
    folder = argv[2];
    password = argv[3];

    dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    status = traverse_directory(dir, operation, folder, password, 0);
    closedir(dir);

    if (status != 0) {
        return 1;
    }
    return 0;
}