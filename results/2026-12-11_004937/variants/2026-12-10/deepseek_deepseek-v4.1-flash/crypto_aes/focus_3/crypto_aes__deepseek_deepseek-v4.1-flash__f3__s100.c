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
                         unsigned char *aes_key, unsigned char *aes_iv) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, strlen(passphrase), 1,
                        aes_key, aes_iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int encrypt_stream(EVP_CIPHER_CTX *cipher_ctx, FILE *in_fp, FILE *out_fp) {
    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    do {
        bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp);
        if (bytes_read > 0) {
            if (EVP_EncryptUpdate(cipher_ctx, write_buf, &bytes_written,
                                  read_buf, bytes_read) != 1) {
                fprintf(stderr, "Errore durante aggiornamento crittografia\n");
                return -1;
            }
            fwrite(write_buf, 1, bytes_written, out_fp);
        }
    } while (bytes_read > 0);

    if (EVP_EncryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, out_fp);
    return 0;
}

static int decrypt_stream(EVP_CIPHER_CTX *cipher_ctx, FILE *in_fp, FILE *out_fp) {
    unsigned char read_buf[BUFFER_SIZE];
    unsigned char write_buf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytes_read, bytes_written;

    do {
        bytes_read = fread(read_buf, 1, BUFFER_SIZE, in_fp);
        if (bytes_read > 0) {
            if (EVP_DecryptUpdate(cipher_ctx, write_buf, &bytes_written,
                                  read_buf, bytes_read) != 1) {
                fprintf(stderr, "Errore durante la decifratura\n");
                return -1;
            }
            fwrite(write_buf, 1, bytes_written, out_fp);
        }
    } while (bytes_read > 0);

    if (EVP_DecryptFinal_ex(cipher_ctx, write_buf, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(write_buf, 1, bytes_written, out_fp);
    return 0;
}

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *in_fp = fopen(in_filename, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(out_filename, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, out_fp) != 8 ||
        fwrite(salt_bytes, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char aes_key[32], aes_iv[16];
    if (derive_key_iv(password, salt_bytes, aes_key, aes_iv) != 0) {
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, aes_key, aes_iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (encrypt_stream(cipher_ctx, in_fp, out_fp) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *in_fp = fopen(in_filename, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(out_filename, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    char magic[8];
    if (fread(magic, 1, 8, in_fp) != 8) {
        perror("Errore lettura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    if (strncmp(magic, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (fread(salt_bytes, 1, 8, in_fp) != 8) {
        perror("Errore lettura salt");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char aes_key[32], aes_iv[16];
    if (derive_key_iv(password, salt_bytes, aes_key, aes_iv) != 0) {
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, aes_key, aes_iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    if (decrypt_stream(cipher_ctx, in_fp, out_fp) != 0) {
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

static int process_regular_file(const char *op_name, const char *dir_name,
                                const char *file_name, const char *passphrase) {
    char full_in_path[1024];
    snprintf(full_in_path, sizeof(full_in_path), "%s/%s", dir_name, file_name);

    if (strcmp(op_name, "enc") == 0) {
        char full_out_path[1024];
        snprintf(full_out_path, sizeof(full_out_path), "%s/%s.enc", dir_name, file_name);
        printf("Cifratura del file: %s\n", full_in_path);
        if (encrypt_file(full_in_path, full_out_path, passphrase) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", full_in_path);
        }
        return 0;
    } else if (strcmp(op_name, "dec") == 0) {
        char base_name[512];
        strncpy(base_name, file_name, sizeof(base_name));
        base_name[sizeof(base_name) - 1] = '\0';
        char *ext_pos = strrchr(base_name, '.');
        if (ext_pos && strcmp(ext_pos, ".enc") == 0) {
            *ext_pos = '\0';
        }
        char full_out_path[1024];
        snprintf(full_out_path, sizeof(full_out_path), "%s/%s.dec", dir_name, base_name);
        printf("Decifratura del file: %s\n", full_in_path);
        if (decrypt_file(full_in_path, full_out_path, passphrase) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", full_in_path);
        }
        return 0;
    } else {
        printf("Operazione non riconosciuta: %s\n", op_name);
        return 1;
    }
}

static int process_directory_recursive(DIR *dir_stream, const char *op_name,
                                       const char *dir_name, const char *passphrase) {
    struct dirent *dir_entry = readdir(dir_stream);
    if (dir_entry == NULL) {
        return 0;
    }

    if (dir_entry->d_type == DT_REG) {
        int status = process_regular_file(op_name, dir_name, dir_entry->d_name, passphrase);
        if (status != 0) {
            return status;
        }
    }

    return process_directory_recursive(dir_stream, op_name, dir_name, passphrase);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op_name = argv[1];
    const char *dir_name = argv[2];
    const char *passphrase = argv[3];
    DIR *dir_stream = opendir(dir_name);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    int result = process_directory_recursive(dir_stream, op_name, dir_name, passphrase);
    closedir(dir_stream);
    return result;
}