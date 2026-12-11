#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fp_in = fopen(in_filename, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(out_filename, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (!RAND_bytes(salt_ptr, sizeof(salt_bytes))) {
        perror("Errore generazione salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    const char *header_text = "Salted__";
    if (fwrite(header_text, 1, 8, fp_out) != 8 || fwrite(salt_ptr, 1, 8, fp_out) != 8) {
        perror("Errore scrittura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)password, strlen(password), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = input_buffer;
    unsigned char *out_ptr = output_buffer;
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(in_ptr, 1, BUFFER_SIZE, fp_in);
        if (bytes_read <= 0) break;
        if (EVP_EncryptUpdate(cipher_ctx, out_ptr, &bytes_written, in_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(fp_in);
            fclose(fp_out);
            return -1;
        }
        fwrite(out_ptr, 1, bytes_written, fp_out);
    }

    if (EVP_EncryptFinal_ex(cipher_ctx, out_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(out_ptr, 1, bytes_written, fp_out);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(fp_in);
    fclose(fp_out);
    return 0;
}

int decrypt_file(const char *in_filename, const char *out_filename, const char *password) {
    FILE *fp_in = fopen(in_filename, "rb");
    if (!fp_in) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *fp_out = fopen(out_filename, "wb");
    if (!fp_out) {
        perror("Errore apertura file in scrittura");
        fclose(fp_in);
        return -1;
    }

    char header_bytes[8];
    char *header_ptr = header_bytes;
    if (fread(header_ptr, 1, 8, fp_in) != 8) {
        perror("Errore lettura header");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    if (strncmp(header_ptr, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char salt_bytes[8];
    unsigned char *salt_ptr = salt_bytes;
    if (fread(salt_ptr, 1, 8, fp_in) != 8) {
        perror("Errore lettura salt");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char key_bytes[32], iv_bytes[16];
    unsigned char *key_ptr = key_bytes;
    unsigned char *iv_ptr = iv_bytes;
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_ptr,
                        (unsigned char*)password, strlen(password), 1, key_ptr, iv_ptr)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    EVP_CIPHER_CTX *cipher_ctx = EVP_CIPHER_CTX_new();
    if (!cipher_ctx) {
        perror("Errore creazione contesto");
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipher_ctx, EVP_aes_256_cbc(), NULL, key_ptr, iv_ptr) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    unsigned char *in_ptr = input_buffer;
    unsigned char *out_ptr = output_buffer;
    int bytes_read, bytes_written;

    for (;;) {
        bytes_read = fread(in_ptr, 1, BUFFER_SIZE, fp_in);
        if (bytes_read <= 0) break;
        if (EVP_DecryptUpdate(cipher_ctx, out_ptr, &bytes_written, in_ptr, bytes_read) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipher_ctx);
            fclose(fp_in);
            fclose(fp_out);
            return -1;
        }
        fwrite(out_ptr, 1, bytes_written, fp_out);
    }

    if (EVP_DecryptFinal_ex(cipher_ctx, out_ptr, &bytes_written) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipher_ctx);
        fclose(fp_in);
        fclose(fp_out);
        return -1;
    }
    fwrite(out_ptr, 1, bytes_written, fp_out);

    EVP_CIPHER_CTX_free(cipher_ctx);
    fclose(fp_in);
    fclose(fp_out);
    return 0;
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
    DIR *dir_ptr = opendir(folder);
    if (!dir_ptr) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry_ptr;
    char input_path[1024];
    char output_path[1024];

    for (;;) {
        entry_ptr = readdir(dir_ptr);
        if (!entry_ptr) break;

        if (entry_ptr->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry_ptr->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry_ptr->d_name);
                printf("Cifratura del file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", input_path);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char name_buffer[512];
                char *name_ptr = name_buffer;
                strncpy(name_ptr, entry_ptr->d_name, sizeof(name_buffer));
                *(name_ptr + sizeof(name_buffer) - 1) = '\0';
                char *dot_ptr = strrchr(name_ptr, '.');
                if (dot_ptr && strcmp(dot_ptr, ".enc") == 0) {
                    *dot_ptr = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, name_ptr);
                printf("Decifratura del file: %s\n", input_path);
                if (decrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", input_path);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(dir_ptr);
                return 1;
            }
        }
    }
    closedir(dir_ptr);
    return 0;
}