#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

enum op_kind {
    OP_INVALID = 0,
    OP_ENC     = 1,
    OP_DEC     = 2
};

static inline enum op_kind classify_operation(const char *operation)
{
    if (strcmp(operation, "enc") == 0) {
        return OP_ENC;
    }
    if (strcmp(operation, "dec") == 0) {
        return OP_DEC;
    }
    return OP_INVALID;
}

static inline int write_salted_header(FILE *fout, const unsigned char *salt)
{
    if (fwrite("Salted__", 1, 8, fout) != 8) {
        return -1;
    }
    if (fwrite(salt, 1, 8, fout) != 8) {
        return -1;
    }
    return 0;
}

/* Returns 0 on success, 1 on header read failure, 2 on bad magic,
 * 3 on salt read failure. */
static inline int read_salted_header(FILE *fin, unsigned char *salt)
{
    char header[8];
    if (fread(header, 1, 8, fin) != 8) {
        return 1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        return 2;
    }
    if (fread(salt, 1, 8, fin) != 8) {
        return 3;
    }
    return 0;
}

static inline int derive_key_iv(const unsigned char *salt, const char *password,
                                unsigned char *key, unsigned char *iv)
{
    return EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                          (unsigned char *)password, strlen(password), 1,
                          key, iv);
}

static inline void strip_enc_suffix(char *filename)
{
    char *dot = strrchr(filename, '.');
    if (dot != NULL && strcmp(dot, ".enc") == 0) {
        *dot = '\0';
    }
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password)
{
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

    /* Scrive header "Salted__" seguito dal salt. */
    if (write_salted_header(fout, salt) != 0) {
        perror("Errore scrittura header");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!derive_key_iv(salt, password, key, iv)) {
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

int decrypt_file(const char *in_filename, const char *out_filename, const char *password)
{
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
    switch (read_salted_header(fin, salt)) {
    case 0:
        break;
    case 1:
        perror("Errore lettura header");
        fclose(fin);
        fclose(fout);
        return -1;
    case 2:
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fin);
        fclose(fout);
        return -1;
    default: /* case 3: salt read failure */
        perror("Errore lettura salt");
        fclose(fin);
        fclose(fout);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!derive_key_iv(salt, password, key, iv)) {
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

int main(int argc, char *argv[])
{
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
        /* Processa solo file regolari. */
        if (entry->d_type != DT_REG) {
            continue;
        }

        snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

        switch (classify_operation(operation)) {
        case OP_DEC: {
            char filename[512];
            strncpy(filename, entry->d_name, sizeof(filename));
            filename[sizeof(filename) - 1] = '\0';
            strip_enc_suffix(filename);
            snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
            printf("Decifratura del file: %s\n", input_path);
            if (decrypt_file(input_path, output_path, password) != 0) {
                fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
            }
            break;
        }
        case OP_ENC:
            snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
            printf("Cifratura del file: %s\n", input_path);
            if (encrypt_file(input_path, output_path, password) != 0) {
                fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
            }
            break;
        case OP_INVALID:
        default:
            printf("Operazione non riconosciuta: %s\n", operation);
            closedir(dir);
            return 1;
        }
    }

    closedir(dir);
    return 0;
}