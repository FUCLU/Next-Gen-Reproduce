#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

/* Byte-wise comparison of the 8 byte "Salted__" magic, used in place of
   strncmp(header, "Salted__", 8).  Returns 1 on a full match, 0 otherwise. */
static int header_matches_salted(const char *header)
{
    const char *magic = "Salted__";
    const char *hp = header;

    while (*magic != '\0') {
        if (*hp != *magic) {
            return 0;
        }
        ++hp;
        ++magic;
    }
    return 1;
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password)
{
    FILE *fin = NULL;
    FILE *fout = NULL;
    EVP_CIPHER_CTX *ctx = NULL;
    unsigned char salt[8];
    unsigned char key[32];
    unsigned char iv[16];
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen = 0;
    int outlen = 0;
    int status = -1;

    fin = fopen(in_filename, "rb");
    if (fin == NULL) {
        perror("Errore apertura file in lettura");
        goto cleanup;
    }

    fout = fopen(out_filename, "wb");
    if (fout == NULL) {
        perror("Errore apertura file in scrittura");
        goto cleanup;
    }

    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        goto cleanup;
    }

    /* Scrive header "Salted__" seguito dal salt. */
    if (fwrite("Salted__", 1, 8, fout) != 8 || fwrite(salt, 1, 8, fout) != 8) {
        perror("Errore scrittura header");
        goto cleanup;
    }

    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char *)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        goto cleanup;
    }

    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL) {
        perror("Errore creazione contesto");
        goto cleanup;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        goto cleanup;
    }

    {
        unsigned char *in_ptr = inbuf;
        unsigned char *out_ptr = outbuf;

        while ((inlen = (int)fread(in_ptr, 1, BUFFER_SIZE, fin)) > 0) {
            if (EVP_EncryptUpdate(ctx, out_ptr, &outlen, in_ptr, inlen) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                goto cleanup;
            }
            fwrite(out_ptr, 1, outlen, fout);
        }

        if (EVP_EncryptFinal_ex(ctx, out_ptr, &outlen) != 1) {
            fprintf(stderr, "Errore finale di crittografia\n");
            goto cleanup;
        }
        fwrite(out_ptr, 1, outlen, fout);
    }

    status = 0;

cleanup:
    if (ctx != NULL) {
        EVP_CIPHER_CTX_free(ctx);
    }
    if (fin != NULL) {
        fclose(fin);
    }
    if (fout != NULL) {
        fclose(fout);
    }
    return status;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password)
{
    FILE *fin = NULL;
    FILE *fout = NULL;
    EVP_CIPHER_CTX *ctx = NULL;
    char header[8];
    unsigned char salt[8];
    unsigned char key[32];
    unsigned char iv[16];
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen = 0;
    int outlen = 0;
    int status = -1;

    fin = fopen(in_filename, "rb");
    if (fin == NULL) {
        perror("Errore apertura file in lettura");
        goto cleanup;
    }

    fout = fopen(out_filename, "wb");
    if (fout == NULL) {
        perror("Errore apertura file in scrittura");
        goto cleanup;
    }

    if (fread(header, 1, 8, fin) != 8) {
        perror("Errore lettura header");
        goto cleanup;
    }
    if (!header_matches_salted(header)) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        goto cleanup;
    }

    if (fread(salt, 1, 8, fin) != 8) {
        perror("Errore lettura salt");
        goto cleanup;
    }

    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char *)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        goto cleanup;
    }

    ctx = EVP_CIPHER_CTX_new();
    if (ctx == NULL) {
        perror("Errore creazione contesto");
        goto cleanup;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        goto cleanup;
    }

    {
        unsigned char *in_ptr = inbuf;
        unsigned char *out_ptr = outbuf;

        while ((inlen = (int)fread(in_ptr, 1, BUFFER_SIZE, fin)) > 0) {
            if (EVP_DecryptUpdate(ctx, out_ptr, &outlen, in_ptr, inlen) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                goto cleanup;
            }
            fwrite(out_ptr, 1, outlen, fout);
        }

        if (EVP_DecryptFinal_ex(ctx, out_ptr, &outlen) != 1) {
            fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
            goto cleanup;
        }
        fwrite(out_ptr, 1, outlen, fout);
    }

    status = 0;

cleanup:
    if (ctx != NULL) {
        EVP_CIPHER_CTX_free(ctx);
    }
    if (fin != NULL) {
        fclose(fin);
    }
    if (fout != NULL) {
        fclose(fout);
    }
    return status;
}

int main(int argc, char *argv[])
{
    char **argp = argv;
    char *program_name = *(argp + 0);

    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", program_name);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = *(argp + 1);
    const char *folder = *(argp + 2);
    const char *password = *(argp + 3);

    DIR *dir = opendir(folder);
    if (!dir) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry = NULL;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(dir)) != NULL) {
        /* Processa solo file regolari. */
        if (entry->d_type != DT_REG) {
            continue;
        }

        snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

        if (strcmp(operation, "enc") == 0) {
            snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
            printf("Cifratura del file: %s\n", input_path);
            if (encrypt_file(input_path, output_path, password) != 0) {
                fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
            }
        } else if (strcmp(operation, "dec") == 0) {
            char filename[512];
            const char *src = entry->d_name;
            char *dst = filename;
            char *dst_end = filename + sizeof(filename) - 1;

            while (dst < dst_end && *src != '\0') {
                *dst++ = *src++;
            }
            *dst = '\0';

            char *dot = NULL;
            char *scan = filename;
            while (*scan != '\0') {
                if (*scan == '.') {
                    dot = scan;
                }
                ++scan;
            }
            if (dot != NULL && strcmp(dot, ".enc") == 0) {
                *dot = '\0';
            }

            snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
            printf("Decifratura del file: %s\n", input_path);
            if (decrypt_file(input_path, output_path, password) != 0) {
                fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
            }
        } else {
            printf("Operazione non riconosciuta: %s\n", operation);
            closedir(dir);
            return 1;
        }
    }

    closedir(dir);
    return 0;
}