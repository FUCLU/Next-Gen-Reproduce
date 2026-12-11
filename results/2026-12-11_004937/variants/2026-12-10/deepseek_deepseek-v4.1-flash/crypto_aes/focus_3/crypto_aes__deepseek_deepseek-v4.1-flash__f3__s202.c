#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

static int derive_key_material(const unsigned char *salt_bytes, const char *passphrase,
                               unsigned char *key_material, unsigned char *iv_vector) {
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_bytes,
                        (unsigned char*)passphrase, strlen(passphrase), 1,
                        key_material, iv_vector)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        return -1;
    }
    return 0;
}

static int write_salted_header(FILE *target, const unsigned char *salt_bytes) {
    if (fwrite("Salted__", 1, 8, target) != 8 ||
        fwrite(salt_bytes, 1, 8, target) != 8) {
        perror("Errore scrittura header");
        return -1;
    }
    return 0;
}

static int read_salted_header(FILE *source, unsigned char *salt_bytes) {
    char header_bytes[8];
    if (fread(header_bytes, 1, 8, source) != 8) {
        perror("Errore lettura header");
        return -1;
    }
    if (strncmp(header_bytes, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        return -1;
    }
    if (fread(salt_bytes, 1, 8, source) != 8) {
        perror("Errore lettura salt");
        return -1;
    }
    return 0;
}

static int encrypt_payload(EVP_CIPHER_CTX *ctx, FILE *source, FILE *target) {
    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int input_len, output_len;

    for (;;) {
        input_len = fread(in_buffer, 1, BUFFER_SIZE, source);
        if (input_len <= 0) {
            break;
        }
        if (EVP_EncryptUpdate(ctx, out_buffer, &output_len, in_buffer, input_len) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            return -1;
        }
        fwrite(out_buffer, 1, output_len, target);
    }

    if (EVP_EncryptFinal_ex(ctx, out_buffer, &output_len) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        return -1;
    }
    fwrite(out_buffer, 1, output_len, target);
    return 0;
}

static int decrypt_payload(EVP_CIPHER_CTX *ctx, FILE *source, FILE *target) {
    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int input_len, output_len;

    for (;;) {
        input_len = fread(in_buffer, 1, BUFFER_SIZE, source);
        if (input_len <= 0) {
            break;
        }
        if (EVP_DecryptUpdate(ctx, out_buffer, &output_len, in_buffer, input_len) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            return -1;
        }
        fwrite(out_buffer, 1, output_len, target);
    }

    if (EVP_DecryptFinal_ex(ctx, out_buffer, &output_len) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        return -1;
    }
    fwrite(out_buffer, 1, output_len, target);
    return 0;
}

int encrypt_file(const char *source_path, const char *target_path, const char *passphrase) {
    FILE *source = fopen(source_path, "rb");
    if (!source) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *target = fopen(target_path, "wb");
    if (!target) {
        perror("Errore apertura file in scrittura");
        fclose(source);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (!RAND_bytes(salt_bytes, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(source);
        fclose(target);
        return -1;
    }

    if (write_salted_header(target, salt_bytes) != 0) {
        fclose(source);
        fclose(target);
        return -1;
    }

    unsigned char key_material[32], iv_vector[16];
    if (derive_key_material(salt_bytes, passphrase, key_material, iv_vector) != 0) {
        fclose(source);
        fclose(target);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(source);
        fclose(target);
        return -1;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key_material, iv_vector) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(source);
        fclose(target);
        return -1;
    }

    if (encrypt_payload(ctx, source, target) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(source);
        fclose(target);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx);
    fclose(source);
    fclose(target);
    return 0;
}

int decrypt_file(const char *source_path, const char *target_path, const char *passphrase) {
    FILE *source = fopen(source_path, "rb");
    if (!source) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *target = fopen(target_path, "wb");
    if (!target) {
        perror("Errore apertura file in scrittura");
        fclose(source);
        return -1;
    }

    unsigned char salt_bytes[8];
    if (read_salted_header(source, salt_bytes) != 0) {
        fclose(source);
        fclose(target);
        return -1;
    }

    unsigned char key_material[32], iv_vector[16];
    if (derive_key_material(salt_bytes, passphrase, key_material, iv_vector) != 0) {
        fclose(source);
        fclose(target);
        return -1;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        perror("Errore creazione contesto");
        fclose(source);
        fclose(target);
        return -1;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key_material, iv_vector) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(ctx);
        fclose(source);
        fclose(target);
        return -1;
    }

    if (decrypt_payload(ctx, source, target) != 0) {
        EVP_CIPHER_CTX_free(ctx);
        fclose(source);
        fclose(target);
        return -1;
    }

    EVP_CIPHER_CTX_free(ctx);
    fclose(source);
    fclose(target);
    return 0;
}

static int handle_regular_file(const char *entry_name, const char *dir_path,
                               const char *mode, const char *secret) {
    char input_path[1024];
    char output_path[1024];

    snprintf(input_path, sizeof(input_path), "%s/%s", dir_path, entry_name);

    if (strcmp(mode, "enc") == 0) {
        snprintf(output_path, sizeof(output_path), "%s/%s.enc", dir_path, entry_name);
        printf("Cifratura del file: %s\n", input_path);
        if (encrypt_file(input_path, output_path, secret) != 0) {
            fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
        }
        return 0;
    } else if (strcmp(mode, "dec") == 0) {
        char base_name[512];
        strncpy(base_name, entry_name, sizeof(base_name));
        base_name[sizeof(base_name) - 1] = '\0';
        char *extension = strrchr(base_name, '.');
        if (extension && strcmp(extension, ".enc") == 0) {
            *extension = '\0';
        }
        snprintf(output_path, sizeof(output_path), "%s/%s.dec", dir_path, base_name);
        printf("Decifratura del file: %s\n", input_path);
        if (decrypt_file(input_path, output_path, secret) != 0) {
            fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
        }
        return 0;
    } else {
        printf("Operazione non riconosciuta: %s\n", mode);
        return 1;
    }
}

static int walk_directory(DIR *dirp, const char *dir_path,
                          const char *mode, const char *secret) {
    struct dirent *entry = readdir(dirp);
    if (!entry) {
        return 0;
    }

    if (entry->d_type == DT_REG) {
        if (handle_regular_file(entry->d_name, dir_path, mode, secret) != 0) {
            return 1;
        }
    }

    return walk_directory(dirp, dir_path, mode, secret);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *mode = argv[1];
    const char *dir_path = argv[2];
    const char *secret = argv[3];

    DIR *dirp = opendir(dir_path);
    if (!dirp) {
        perror("Errore apertura cartella");
        return 1;
    }

    int status = walk_directory(dirp, dir_path, mode, secret);
    closedir(dirp);
    return status;
}