#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *input_file, const char *output_file, const char *passphrase) {
    FILE *in_fp = fopen(input_file, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(output_file, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (!RAND_bytes(salt_ptr, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, out_fp) != 8 || fwrite(salt_ptr, 1, 8, out_fp) != 8) {
        perror("Errore scrittura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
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

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = in_buffer;
    unsigned char *out_ptr = out_buffer;
    int bytes_read, bytes_written;

    while ((bytes_read = fread(in_ptr, 1, BUFFER_SIZE, in_fp)) > 0) {
        if (EVP_EncryptUpdate(cipher_ctx, out_ptr, &bytes_written, in_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_fp);
            fclose(out_fp);
            return -1;
        }
        fwrite(out_ptr, 1, bytes_written, out_fp);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(out_ptr, 1, bytes_written, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

int decrypt_file(const char *input_file, const char *output_file, const char *passphrase) {
    FILE *in_fp = fopen(input_file, "rb");
    if (!in_fp) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *out_fp = fopen(output_file, "wb");
    if (!out_fp) {
        perror("Errore apertura file in scrittura");
        fclose(in_fp);
        return -1;
    }

    char magic_header[8];
    char *header_ptr = magic_header;
    if (fread(header_ptr, 1, 8, in_fp) != 8) {
        perror("Errore lettura header");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    if (strncmp(header_ptr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (fread(salt_ptr, 1, 8, in_fp) != 8) {
        perror("Errore lettura salt");
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)passphrase, strlen(passphrase), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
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

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }

    unsigned char in_buffer[BUFFER_SIZE];
    unsigned char out_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = in_buffer;
    unsigned char *out_ptr = out_buffer;
    int bytes_read, bytes_written;

    while ((bytes_read = fread(in_ptr, 1, BUFFER_SIZE, in_fp)) > 0) {
        if (EVP_DecryptUpdate(cipher_ctx, out_ptr, &bytes_written, in_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(in_fp);
            fclose(out_fp);
            return -1;
        }
        fwrite(out_ptr, 1, bytes_written, out_fp);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(in_fp);
        fclose(out_fp);
        return -1;
    }
    fwrite(out_ptr, 1, bytes_written, out_fp);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(in_fp);
    fclose(out_fp);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", *(argv + 0));
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *op = *(argv + 1);
    const char *dir_path = *(argv + 2);
    const char *passphrase = *(argv + 3);
    DIR *dir_stream = opendir(dir_path);
    if (!dir_stream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dir_entry;
    char in_path[1024];
    char out_path[1024];

    while ((dir_entry = readdir(dir_stream)) != NULL) {
        // Processa solo file regolari.
        if (dir_entry->d_type == DT_REG) {
            snprintf(in_path, sizeof(in_path), "%s/%s", dir_path, dir_entry->d_name);

            if (strcmp(op, "enc") == 0) {
                snprintf(out_path, sizeof(out_path), "%s/%s.enc", dir_path, dir_entry->d_name);
                printf("Cifratura del file: %s\n", in_path);
                if (encrypt_file(in_path, out_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", in_path);
                }
            } else if (strcmp(op, "dec") == 0) {
                char base_name[512];
                strncpy(base_name, dir_entry->d_name, sizeof(base_name));
                *(base_name + sizeof(base_name) - 1) = '\0';
                char *dot_pos = strrchr(base_name, '.');
                if (dot_pos && strcmp(dot_pos, ".enc") == 0) {
                    *dot_pos = '\0';
                }
                snprintf(out_path, sizeof(out_path), "%s/%s.dec", dir_path, base_name);
                printf("Decifratura del file: %s\n", in_path);
                if (decrypt_file(in_path, out_path, passphrase) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", in_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", op);
                closedir(dir_stream);
                return 1;
            }
        }
    }
    closedir(dir_stream);
    return 0;
}