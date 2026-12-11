#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *input_filename, const char *output_filename, const char *password) {
    FILE *input_file = fopen(input_filename, "rb");
    if (!input_file) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *output_file = fopen(output_filename, "wb");
    if (!output_file) {
        perror("Error opening file for writing");
        fclose(input_file);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Error generating salt");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    // Writes the header "Salted__" followed by the salt.
    if (fwrite("Salted__", 1, 8, output_file) != 8 || fwrite(salt, 1, 8, output_file) != 8) {
        perror("Error writing header");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    EVP_CIPHER_CTX *encryption_context = EVP_CIPHER_CTX_new();
    if (!encryption_context) {
        perror("Error creating context");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    if (EVP_EncryptInit_ex(encryption_context, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing encryption\n");
        EVP_CIPHER_CTX_free(encryption_context);
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int input_length, output_length;

    while ((input_length = fread(input_buffer, 1, BUFFER_SIZE, input_file)) > 0) {
        if (EVP_EncryptUpdate(encryption_context, output_buffer, &output_length, input_buffer, input_length) != 1) {
            fprintf(stderr, "Error during encryption update\n");
            EVP_CIPHER_CTX_free(encryption_context);
            fclose(input_file);
            fclose(output_file);
            return -1;
        }
        fwrite(output_buffer, 1, output_length, output_file);
    }

    if (EVP_EncryptFinal_ex(encryption_context, output_buffer, &output_length) != 1) {
        fprintf(stderr, "Error during final encryption\n");
        EVP_CIPHER_CTX_free(encryption_context);
        fclose(input_file);
        fclose(output_file);
        return -1;
    }
    fwrite(output_buffer, 1, output_length, output_file);

    EVP_CIPHER_CTX_free(encryption_context);
    fclose(input_file);
    fclose(output_file);
    return 0;
}

int decrypt_file(const char *input_filename, const char *output_filename, const char *password) {
    FILE *input_file = fopen(input_filename, "rb");
    if (!input_file) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *output_file = fopen(output_filename, "wb");
    if (!output_file) {
        perror("Error opening file for writing");
        fclose(input_file);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, input_file) != 8) {
        perror("Error reading header");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Invalid file format (missing header)\n");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, 8, input_file) != 8) {
        perror("Error reading salt");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    EVP_CIPHER_CTX *decryption_context = EVP_CIPHER_CTX_new();
    if (!decryption_context) {
        perror("Error creating context");
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    if (EVP_DecryptInit_ex(decryption_context, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing decryption\n");
        EVP_CIPHER_CTX_free(decryption_context);
        fclose(input_file);
        fclose(output_file);
        return -1;
    }

    unsigned char input_buffer[BUFFER_SIZE];
    unsigned char output_buffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int input_length, output_length;

    while ((input_length = fread(input_buffer, 1, BUFFER_SIZE, input_file)) > 0) {
        if (EVP_DecryptUpdate(decryption_context, output_buffer, &output_length, input_buffer, input_length) != 1) {
            fprintf(stderr, "Error during decryption update\n");
            EVP_CIPHER_CTX_free(decryption_context);
            fclose(input_file);
            fclose(output_file);
            return -1;
        }
        fwrite(output_buffer, 1, output_length, output_file);
    }

    if (EVP_DecryptFinal_ex(decryption_context, output_buffer, &output_length) != 1) {
        fprintf(stderr, "Error during final decryption. Verify the password or the file.\n");
        EVP_CIPHER_CTX_free(decryption_context);
        fclose(input_file);
        fclose(output_file);
        return -1;
    }
    fwrite(output_buffer, 1, output_length, output_file);

    EVP_CIPHER_CTX_free(decryption_context);
    fclose(input_file);
    fclose(output_file);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage: %s <operation> <folder> <password>\n", argv[0]);
        printf("Operations: enc (encryption) or dec (decryption)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folder = argv[2];
    const char *password = argv[3];
    DIR *directory = opendir(folder);
    if (!directory) {
        perror("Error opening folder");
        return 1;
    }

    struct dirent *entry;
    char input_path[1024];
    char output_path[1024];

    while ((entry = readdir(directory)) != NULL) {
        // Process only regular files.
        if (entry->d_type == DT_REG) {
            snprintf(input_path, sizeof(input_path), "%s/%s", folder, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(output_path, sizeof(output_path), "%s/%s.enc", folder, entry->d_name);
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
                snprintf(output_path, sizeof(output_path), "%s/%s.dec", folder, filename);
                printf("Decryption of file: %s\n", input_path);
                if (decrypt_file(input_path, output_path, password) != 0) {
                    fprintf(stderr, "Error during decryption of %s\n", input_path);
                }
            } else {
                printf("Unrecognized operation: %s\n", operation);
                closedir(directory);
                return 1;
            }
        }
    }
    closedir(directory);
    return 0;
}