#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

typedef struct {
    FILE *fin;
    FILE *fout;
    unsigned char salt[8];
    unsigned char key[32];
    unsigned char iv[16];
    EVP_CIPHER_CTX *ctx;
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;
} EncryptionContext;

typedef struct {
    FILE *fin;
    FILE *fout;
    unsigned char salt[8];
    unsigned char key[32];
    unsigned char iv[16];
    EVP_CIPHER_CTX *ctx;
    unsigned char inbuf[BUFFER_SIZE];
    unsigned char outbuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inlen, outlen;
} DecryptionContext;

void handle_error(const char *message) {
    perror(message);
    exit(1);
}

int read_header(FILE *fin, char *header, size_t size) {
    if (fread(header, 1, size, fin) != size) {
        handle_error("Errore lettura header");
        return -1;
    }
    return 0;
}

int read_salt(FILE *fin, unsigned char *salt) {
    if (fread(salt, 1, sizeof(salt), fin) != sizeof(salt)) {
        handle_error("Errore lettura salt");
        return -1;
    }
    return 0;
}

int generate_key_iv(unsigned char *salt, const char *password, size_t password_len, unsigned char *key, unsigned char *iv) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt, (unsigned char*)password, password_len, 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

int encrypt_file_helper(EncryptionContext *ctx) {
    while ((ctx->inlen = fread(ctx->inbuf, 1, BUFFER_SIZE, ctx->fin)) > 0) {
        if (EVP_EncryptUpdate(ctx->ctx, ctx->outbuf, &ctx->outlen, ctx->inbuf, ctx->inlen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            return -1;
        }
        fwrite(ctx->outbuf, 1, ctx->outlen, ctx->fout);
    }

    if (EVP_EncryptFinal_ex(ctx->ctx, ctx->outbuf, &ctx->outlen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(ctx->outbuf, 1, ctx->outlen, ctx->fout);

    return 0;
}

int decrypt_file_helper(DecryptionContext *ctx) {
    while ((ctx->inlen = fread(ctx->inbuf, 1, BUFFER_SIZE, ctx->fin)) > 0) {
        if (EVP_DecryptUpdate(ctx->ctx, ctx->outbuf, &ctx->outlen, ctx->inbuf, ctx->inlen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            return -1;
        }
        fwrite(ctx->outbuf, 1, ctx->outlen, ctx->fout);
    }

    if (EVP_DecryptFinal_ex(ctx->ctx, ctx->outbuf, &ctx->outlen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(ctx->outbuf, 1, ctx->outlen, ctx->fout);

    return 0;
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    EncryptionContext ctx;
    ctx.fin = fopen(in_filename, "rb");
    if (!ctx.fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    ctx.fout = fopen(out_filename, "wb");
    if (!ctx.fout) {
        perror("Errore apertura file in scrittura");
        fclose(ctx.fin);
        return -1;
    }

    if (!RAND_bytes(ctx.salt, sizeof(ctx.salt))) {
        perror("Errore generazione salt");
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, ctx.fout) != 8 || fwrite(ctx.salt, 1, 8, ctx.fout) != 8) {
        perror("Errore scrittura header");
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (generate_key_iv(ctx.salt, password, strlen(password), ctx.key, ctx.iv) != 0) {
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    ctx.ctx = EVP_CIPHER_CTX_new();
    if (!ctx.ctx) {
        perror("Errore creazione contesto");
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (EVP_EncryptInit_ex(ctx.ctx, EVP_aes_256_cbc(), NULL, ctx.key, ctx.iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx.ctx);
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (encrypt_file_helper(&ctx) != 0) {
        EVP_CIPHER_CTX_free(ctx.ctx);
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx.ctx);
    fclose(ctx.fin);
    fclose(ctx.fout);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    DecryptionContext ctx;
    ctx.fin = fopen(in_filename, "rb");
    if (!ctx.fin) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    ctx.fout = fopen(out_filename, "wb");
    if (!ctx.fout) {
        perror("Errore apertura file in scrittura");
        fclose(ctx.fin);
        return -1;
    }

    char header[8];
    if (read_header(ctx.fin, header, sizeof(header)) != 0) {
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (read_salt(ctx.fin, ctx.salt) != 0) {
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (generate_key_iv(ctx.salt, password, strlen(password), ctx.key, ctx.iv) != 0) {
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    ctx.ctx = EVP_CIPHER_CTX_new();
    if (!ctx.ctx) {
        perror("Errore creazione contesto");
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (EVP_DecryptInit_ex(ctx.ctx, EVP_aes_256_cbc(), NULL, ctx.key, ctx.iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx.ctx);
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    if (decrypt_file_helper(&ctx) != 0) {
        EVP_CIPHER_CTX_free(ctx.ctx);
        fclose(ctx.fin);
        fclose(ctx.fout);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx.ctx);
    fclose(ctx.fin);
    fclose(ctx.fout);
    return 0;
}

void process_file(const char *operation, const char *input_path, const char *output_path, const char *password) {
    if (strcmp(operation, "enc") == 0) {
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
    } else if (strcmp(operation, "dec") == 0) {
        char filename[512];
        strncpy(filename, input_path, sizeof(filename));
        filename[sizeof(filename)-1] = '\0';
        char *dot = strrchr(filename, '.');
        if (dot && strcmp(dot, ".enc") == 0) {
            *dot = '\0';
        }
        snprintf(output_path, sizeof(output_path), "%s/%s.dec", input_path, filename);
        printf("Decifratura del file: %s\n", input_path);
        if (decrypt_file(input_path, output_path, password) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
        }
    } else {
        printf("Operazione non riconosciuta: %s\n", operation);
    }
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
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);
            snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
            process_file(operation, input_path, output_path, password);
        }
    }
    closedir(dir);
    return 0;
}