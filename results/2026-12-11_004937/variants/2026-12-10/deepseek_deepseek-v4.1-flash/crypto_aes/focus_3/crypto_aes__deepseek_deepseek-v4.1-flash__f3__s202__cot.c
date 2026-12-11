#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024
#define SALT_SIZE 8
#define KEY_SIZE 32
#define IV_SIZE 16
#define PATH_CAPACITY 1024
#define NAME_CAPACITY 512
#define STREAM_RECURSION_LIMIT 64
#define ENTRY_RECURSION_LIMIT 64

#define MODE_ENCRYPT 0
#define MODE_DECRYPT 1

#define ENTRY_CONTINUE 0
#define ENTRY_ABORT 1

#define SALTED_HEADER "Salted__"

/*
 * Helpers extracted from the original monolithic bodies.
 * Every helper keeps the exact error message and error ordering of the
 * original inline code so that observable output is byte-identical.
 */

static int write_salted_header(FILE *fout, const unsigned char *salt)
{
    if (fwrite(SALTED_HEADER, 1, SALT_SIZE, fout) != SALT_SIZE) {
        return -1;
    }
    if (fwrite(salt, 1, SALT_SIZE, fout) != SALT_SIZE) {
        return -1;
    }
    return 0;
}

static int read_salted_header(FILE *fin, unsigned char *salt)
{
    char header[SALT_SIZE];

    if (fread(header, 1, SALT_SIZE, fin) != SALT_SIZE) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(header, SALTED_HEADER, SALT_SIZE) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt, 1, SALT_SIZE, fin) != SALT_SIZE) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static int derive_key_and_iv(const unsigned char *salt, const char *password,
                             unsigned char *key, unsigned char *iv)
{
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char *)password, strlen(password), 1,
                        key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

/*
 * Reads at most one chunk from fin, feeds it to the requested EVP update
 * function and writes the produced ciphertext/plaintext to fout.
 *
 * Return value:
 *   1 -> one chunk was consumed and written
 *   0 -> end of input reached (explicit base case of the recursion)
 *  -1 -> EVP update failed (error already reported)
 */
static int pump_chunk(int mode, EVP_CIPHER_CTX *ctx, FILE *fin, FILE *fout,
                      unsigned char *inbuf, unsigned char *outbuf)
{
    int inlen = (int)fread(inbuf, 1, BUFFER_SIZE, fin);
    int outlen = 0;
    int ok;

    if (inlen <= 0) {
        return 0;
    }

    if (mode == MODE_ENCRYPT) {
        ok = EVP_EncryptUpdate(ctx, outbuf, &outlen, inbuf, inlen);
    } else {
        ok = EVP_DecryptUpdate(ctx, outbuf, &outlen, inbuf, inlen);
    }

    if (ok != 1) {
        fprintf(stderr, "%s", (mode == MODE_ENCRYPT)
                                  ? "Errore durante aggiornamento crittografia\n"
                                  : "Errore durante la decifratura\n");
        return -1;
    }

    fwrite(outbuf, 1, outlen, fout);
    return 1;
}

/*
 * Bounded recursion over the input stream: one chunk per frame, with two
 * explicit base cases (chunk failure and end-of-input).  Once the depth
 * limit is reached the remaining data is drained iteratively, so stack
 * usage stays constant for arbitrarily large files.
 */
static int pump_stream_recursive(int mode, EVP_CIPHER_CTX *ctx, FILE *fin,
                                 FILE *fout, unsigned char *inbuf,
                                 unsigned char *outbuf, int depth)
{
    int status = pump_chunk(mode, ctx, fin, fout, inbuf, outbuf);
    int more;

    if (status < 0) {
        return -1;
    }
    if (status == 0) {
        return 0;
    }

    if (depth >= STREAM_RECURSION_LIMIT) {
        do {
            more = pump_chunk(mode, ctx, fin, fout, inbuf, outbuf);
            if (more < 0) {
                return -1;
            }
        } while (more > 0);
        return 0;
    }

    return pump_stream_recursive(mode, ctx, fin, fout, inbuf, outbuf,
                                 depth + 1);
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin;
    FILE *fout;
    unsigned char salt[SALT_SIZE];
    unsigned char key[KEY_SIZE];
    unsigned char iv[IV_SIZE];
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    EVP_CIPHER_CTX *ctx;
    int outlen = 0;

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

    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    /* Scrive header "Salted__" seguito dal salt. */
    if (write_salted_header(fout, salt) != 0) {
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    if (derive_key_and_iv(salt, password, key, iv) != 0) {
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

    if (pump_stream_recursive(MODE_ENCRYPT, ctx, fin, fout,
                              inbuf, outbuf, 0) != 0) {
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
    fwrite(outbuf, 1, outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fin;
    FILE *fout;
    unsigned char salt[SALT_SIZE];
    unsigned char key[KEY_SIZE];
    unsigned char iv[IV_SIZE];
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    EVP_CIPHER_CTX *ctx;
    int outlen = 0;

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

    if (derive_key_and_iv(salt, password, key, iv) != 0) {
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

    if (pump_stream_recursive(MODE_DECRYPT, ctx, fin, fout,
                              inbuf, outbuf, 0) != 0) {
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
    fwrite(outbuf, 1, outlen, fout);

    EVP_CIPHER_CTX_free(ctx);
    fclose(fin);
    fclose(fout);
    return 0;
}

/*
 * Handles a single regular directory entry.
 * Returns ENTRY_CONTINUE to keep scanning, ENTRY_ABORT when the requested
 * operation is unknown (caller must terminate with exit code 1).
 */
static int handle_regular_file(const char *operation, const char *folder,
                               const char *entry_name, const char *password)
{
    char input_path[PATH_CAPACITY];
    char output_path[PATH_CAPACITY];

    snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry_name);

    if (strcmp(operation, "enc") == 0) {
        snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry_name);
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
        return ENTRY_CONTINUE;
    }

    if (strcmp(operation, "dec") == 0) {
        char filename[NAME_CAPACITY];
        char *dot;

        strncpy(filename, entry_name, sizeof(filename));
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
        return ENTRY_CONTINUE;
    }

    printf("Operazione non riconosciuta: %s\n", operation);
    return ENTRY_ABORT;
}

/*
 * Bounded recursion over readdir(): one entry per frame with two explicit
 * base cases (no more entries, abort requested).  After the depth limit the
 * remaining entries are consumed iteratively so the stack stays bounded even
 * for very large directories.  readdir() order is preserved.
 */
static int walk_directory_recursive(DIR *dir, const char *operation,
                                    const char *folder, const char *password,
                                    int depth)
{
    struct dirent *entry = readdir(dir);

    if (entry == NULL) {
        return ENTRY_CONTINUE;
    }

    /* Processa solo file regolari. */
    if (entry->d_type == DT_REG) {
        if (handle_regular_file(operation, folder, entry->d_name,
                                password) != ENTRY_CONTINUE) {
            return ENTRY_ABORT;
        }
    }

    if (depth >= ENTRY_RECURSION_LIMIT) {
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_type == DT_REG) {
                if (handle_regular_file(operation, folder, entry->d_name,
                                        password) != ENTRY_CONTINUE) {
                    return ENTRY_ABORT;
                }
            }
        }
        return ENTRY_CONTINUE;
    }

    return walk_directory_recursive(dir, operation, folder, password,
                                    depth + 1);
}

int main(int argc, char *argv[]) {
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

    status = walk_directory_recursive(dir, operation, folder, password, 0);
    closedir(dir);

    if (status != ENTRY_CONTINUE) {
        return 1;
    }
    return 0;
}