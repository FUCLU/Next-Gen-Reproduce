#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

static int derive_key_iv(const char *passphrase, const unsigned char *salt_bytes,
                         unsigned char *derived_key, unsigned char *init_vec);
static int write_encryption_header(FILE *dst_file, const unsigned char *salt_bytes);
static int read_encryption_header(FILE *src_file, unsigned char *salt_bytes);
static int encrypt_stream(FILE *src_file, FILE *dst_file, EVP_CIPHER_CTX *cipher_ctx,
                          unsigned char *read_buf, unsigned char *write_buf);
static int decrypt_stream(FILE *src_file, FILE *dst_file, EVP_CIPHER_CTX *cipher_ctx,
                          unsigned char *read_buf, unsigned char *write_buf);
static int encrypt_file(const char *in_filename, const char *out_filename, const char *passphrase);
static int decrypt_file(const char *in_filename, const char *out_filename, const char *passphrase);
static int process_regular_file(const char *dir_path, const char *name,
                                const char *action, const char *passphrase);
static int process_entries(DIR *dir_stream, const char *dir_path,
                           const char *action, const char *passphrase);

static int derive_key_iv(const char *passphrase, const unsigned char *salt_bytes,
                         unsigned char *derived_key, unsigned char *init_vec) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, strlen(passphrase), 1,
                        derived_key, init_vec)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int write_encryption_header(FILE *dst_file, const unsigned char *salt_bytes) {
    if (fwrite("Salted__", 1, 8, dst_file) != 8 ||
        fwrite(salt_bytes, 1, 8, dst_file) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static int read_encryption_header(FILE *src_file, unsigned char *salt_bytes) {
    char magic[8];
    if (fread(magic, 1, 8, src_file) != 8) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(magic, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt_bytes, 1, 8, src_file) != 8) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static int encrypt_stream(FILE *src_file, FILE *dst_file, EVP_CIPHER_CTX *cipher_ctx,
                          unsigned char *read_buf, unsigned char *write_buf) {
    int bytes_read = fread(read_buf, 1, BUFFER_SIZE, src_file);
    if (bytes_read <= 0) {
        return 0;
    }
    int bytes_written;
    if (EVP_EncryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
        fprintf(stderr, "Errore durante aggiornamento crittografia\n");
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst_file);
    return encrypt_stream(src_file, dst_file, cipher_ctx, read_buf, write_buf);
}

static int decrypt_stream(FILE *src_file, FILE *dst_file, EVP_CIPHER_CTX *cipher_ctx,
                          unsigned char *read_buf, unsigned char *write_buf) {
    int bytes_read = fread(read_buf, 1, BUFFER_SIZE, src_file);
    if (bytes_read <= 0) {
        return 0;
    }
    int bytes_written;
    if (EVP_DecryptUpdate(cipher_ctx, write_buf, &bytes_written, read_buf, bytes_read) != 1) {
        fprintf(stderr, "Errore durante la decifratura\n");
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst_file);
    return decrypt_stream(src_file, dst_file, cipher_ctx, read_buf, write_buf);
}

static int encrypt_file(const char *in_filename, const char *out_filename, const char *passphrase) {
    FILE *src_file = fopen(in_filename, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(out_filename, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (write_encryption_header(dst_file, salt_bytes) != 0) {
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char derived_key[32], init_vec[16];
    if (derive_key_iv(passphrase, salt_bytes, derived_key, init_vec) != 0) {
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, derived_key, init_vec) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    if (encrypt_stream(src_file, dst_file, cipher_ctx, read_buf, write_buf) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    int bytes_written;
    if (EVP_EncryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

static int decrypt_file(const char *in_filename, const char *out_filename, const char *passphrase) {
    FILE *src_file = fopen(in_filename, "rb");
    if (!src_file) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dst_file = fopen(out_filename, "wb");
    if (!dst_file) {
        perror("Errore apertura file in scrittura");
        fclose(src_file);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (read_encryption_header(src_file, salt_bytes) != 0) {
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char derived_key[32], init_vec[16];
    if (derive_key_iv(passphrase, salt_bytes, derived_key, init_vec) != 0) {
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, derived_key, init_vec) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    if (decrypt_stream(src_file, dst_file, cipher_ctx, read_buf, write_buf) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }

    int bytes_written;
    if (EVP_DecryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(src_file);
        fclose(dst_file);
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, dst_file);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(src_file);
    fclose(dst_file);
    return 0;
}

static int process_regular_file(const char *dir_path, const char *name,
                                const char *action, const char *passphrase) {
    char src_path[1024];
    char dst_path[1024];
    snprintf(src_path, sizeof(src_path), "%s/%s", dir_path, name);

    if (strcmp(action, "enc") == 0) {
        snprintf(dst_path, sizeof(dst_path), "%s/%s.enc", dir_path, name);
        printf("Cifratura del file: %s\n", src_path);
        if (encrypt_file(src_path, dst_path, passphrase) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", src_path);
        }
        return 0;
    } else if (strcmp(action, "dec") == 0) {
        char base_name[512];
        strncpy(base_name, name, sizeof(base_name));
        base_name[sizeof(base_name)-1] = '\0';
        char *ext_pos = strrchr(base_name, '.');
        if (ext_pos && strcmp(ext_pos, ".enc") == 0) {
            *ext_pos = '\0';
        }
        snprintf(dst_path, sizeof(dst_path), "%s/%s.dec", dir_path, base_name);
        printf("Decifratura del file: %s\n", src_path);
        if (decrypt_file(src_path, dst_path, passphrase) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", src_path);
        }
        return 0;
    } else {
        printf("Operazione non riconosciuta: %s\n", action);
        return 1;
    }
}

static int process_entries(DIR *dir_stream, const char *dir_path,
                           const char *action, const char *passphrase) {
    struct dirent *dir_entry = readdir(dir_stream);
    if (dir_entry == NULL) {
        return 0;
    }
    if (dir_entry->d_type == DT_REG) {
        int status = process_regular_file(dir_path, dir_entry->d_name, action, passphrase);
        if (status != 0) {
            return status;
        }
    }
    return process_entries(dir_stream, dir_path, action, passphrase);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *action = argv[1];
    const char *dir_path = argv[2];
    const char *passphrase = argv[3];
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    int status = process_entries(dir_stream, dir_path, action, passphrase);
    closedir(dir_stream);
    return status;
}