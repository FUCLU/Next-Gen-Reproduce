#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *input_file, const char *output_file, const char *password) {
    FILE *input_stream = fopen(input_file, "rb");
    if (!input_stream) {
        perror("Error opening input file for reading");
        return -1;
    }
    FILE *output_stream = fopen(output_file, "wb");
    if (!output_stream) {
        perror("Error opening output file for writing");
        fclose(input_stream);
        return -1;
    }

    unsigned char salt_buffer[8];
    if (!RAND_bytes(salt_buffer, sizeof(salt_buffer))) {
        perror("Error generating salt");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    // Write header "Salted__" followed by the salt.
    if (fwrite("Salted__", 1, 8, output_stream) != 8 || fwrite(salt_buffer, 1, 8, output_stream) != 8) {
        perror("Error writing header");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    unsigned char key_buffer[32], iv_buffer[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buffer,
                        (unsigned char*)password, strlen(password), 1, key_buffer, iv_buffer)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    EVP_CIPHER_CTX *encryption_context = EVP_CIPHER_CTX_new();
    if (!encryption_context) {
        perror("Error creating encryption context");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    if (EVP_EncryptInit_ex(encryption_context, EVP_aes_256_cbc(), NULL, key_buffer, iv_buffer) != 1) {
        fprintf(stderr, "Error initializing encryption\n");
        EVP_CIPHER_CTX_free(encryption_context);
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_length, write_length;

    while ((read_length = fread(input_buffer, 1, BUFFER_SIZE, input_stream)) > 0) {
        if (EVP_EncryptUpdate(encryption_context, output_buffer, &write_length, input_buffer, read_length) != 1) {
            fprintf(stderr, "Error during encryption update\n");
            EVP_CIPHER_CTX_free(encryption_context);
            fclose(input_stream);
            fclose(output_stream);
            return -1;
        }
        fwrite(output_buffer, 1, write_length, output_stream);
    }

    if (EVP_EncryptFinal_ex(encryption_context, output_buffer, &write_length) != 1) {
        fprintf(stderr, "Error during encryption finalization\n");
        EVP_CIPHER_CTX_free(encryption_context);
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }
    fwrite(output_buffer, 1, write_length, output_stream);

    EVP_CIPHER_CTX_free(encryption_context);
    fclose(input_stream);
    fclose(output_stream);
    return 0;
}

int decrypt_file(const char *input_file, const char *output_file, const char *password) {
    FILE *input_stream = fopen(input_file, "rb");
    if (!input_stream) {
        perror("Error opening input file for reading");
        return -1;
    }
    FILE *output_stream = fopen(output_file, "wb");
    if (!output_stream) {
        perror("Error opening output file for writing");
        fclose(input_stream);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, input_stream) != 8) {
        perror("Error reading header");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Invalid file format (missing header)\n");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    unsigned char salt_buffer[8];
    if (fread(salt_buffer, 1, 8, input_stream) != 8) {
        perror("Error reading salt");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    unsigned char key_buffer[32], iv_buffer[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt_buffer,
                        (unsigned char*)password, strlen(password), 1, key_buffer, iv_buffer)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    EVP_CIPHER_CTX *decryption_context = EVP_CIPHER_CTX_new();
    if (!decryption_context) {
        perror("Error creating decryption context");
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    if (EVP_DecryptInit_ex(decryption_context, EVP_aes_256_cbc(), NULL, key_buffer, iv_buffer) != 1) {
        fprintf(stderr, "Error initializing decryption\n");
        EVP_CIPHER_CTX_free(decryption_context);
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int read_length, write_length;

    while ((read_length = fread(input_buffer, 1, BUFFER_SIZE, input_stream)) > 0) {
        if (EVP_DecryptUpdate(decryption_context, output_buffer, &write_length, input_buffer, read_length) != 1) {
            fprintf(stderr, "Error during decryption update\n");
            EVP_CIPHER_CTX_free(decryption_context);
            fclose(input_stream);
            fclose(output_stream);
            return -1;
        }
        fwrite(output_buffer, 1, write_length, output_stream);
    }

    if (EVP_DecryptFinal_ex(decryption_context, output_buffer, &write_length) != 1) {
        fprintf(stderr, "Error during decryption finalization. Verify password or file.\n");
        EVP_CIPHER_CTX_free(decryption_context);
        fclose(input_stream);
        fclose(output_stream);
        return -1;
    }
    fwrite(output_buffer, 1, write_length, output_stream);

    EVP_CIPHER_CTX_free(decryption_context);
    fclose(input_stream);
    fclose(output_stream);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage: %s <operation> <directory> <password>\n", argv[0]);
        printf("Operations: enc (encryption) or dec (decryption)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *directory = argv[2];
    const char *password = argv[3];
    DIR *directory_stream = opendir(directory);
    if (!directory_stream) {
        perror("Error opening directory");
        return 1;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(directory_stream)) != NULL) {
        // Process only regular files.
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", directory, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", directory, entry->d_name);
                printf("Encryption of file: %s\n", input_path);
                if (encrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Error during encryption of %s\n", input_path);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", directory, filename);
                printf("Decryption of file: %s\n", input_path);
                if (decrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Error during decryption of %s\n", input_path);
                }
            } else {
                printf("Unrecognized operation: %s\n", operation);
                closedir(directory_stream);
                return 1;
            }
        }
    }
    closedir(directory_stream);
    return 0;
}