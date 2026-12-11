#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *inputFile, const char *outputFile, const char *password) {
    FILE *fileInput = fopen(inputFile, "rb");
    if (!fileInput) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *fileOutput = fopen(outputFile, "wb");
    if (!fileOutput) {
        perror("Error opening file for writing");
        fclose(fileInput);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Error generating salt");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    // Write header "Salted__" followed by the salt.
    if (fwrite("Salted__", 1, 8, fileOutput) != 8 || fwrite(salt, 1, 8, fileOutput) != 8) {
        perror("Error writing header");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    EVP_CIPHER_CTX *encryptionContext = EVP_CIPHER_CTX_new();
    if (!encryptionContext) {
        perror("Error creating context");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    if (EVP_EncryptInit_ex(encryptionContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing encryption\n");
        EVP_CIPHER_CTX_free(encryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inputLength, outputLength;

    while ((inputLength = fread(inputBuffer, 1, BUFFER_SIZE, fileInput)) > 0) {
        if (EVP_EncryptUpdate(encryptionContext, outputBuffer, &outputLength, inputBuffer, inputLength) != 1) {
            fprintf(stderr, "Error during encryption update\n");
            EVP_CIPHER_CTX_free(encryptionContext);
            fclose(fileInput);
            fclose(fileOutput);
            return -1;
        }
        fwrite(outputBuffer, 1, outputLength, fileOutput);
    }

    if (EVP_EncryptFinal_ex(encryptionContext, outputBuffer, &outputLength) != 1) {
        fprintf(stderr, "Error during final encryption\n");
        EVP_CIPHER_CTX_free(encryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    fwrite(outputBuffer, 1, outputLength, fileOutput);

    EVP_CIPHER_CTX_free(encryptionContext);
    fclose(fileInput);
    fclose(fileOutput);
    return 0;
}

int decrypt_file(const char *inputFile, const char *outputFile, const char *password) {
    FILE *fileInput = fopen(inputFile, "rb");
    if (!fileInput) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *fileOutput = fopen(outputFile, "wb");
    if (!fileOutput) {
        perror("Error opening file for writing");
        fclose(fileInput);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, fileInput) != 8) {
        perror("Error reading header");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Invalid file format (missing header)\n");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, 8, fileInput) != 8) {
        perror("Error reading salt");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    EVP_CIPHER_CTX *decryptionContext = EVP_CIPHER_CTX_new();
    if (!decryptionContext) {
        perror("Error creating context");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    if (EVP_DecryptInit_ex(decryptionContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing decryption\n");
        EVP_CIPHER_CTX_free(decryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int inputLength, outputLength;

    while ((inputLength = fread(inputBuffer, 1, BUFFER_SIZE, fileInput)) > 0) {
        if (EVP_DecryptUpdate(decryptionContext, outputBuffer, &outputLength, inputBuffer, inputLength) != 1) {
            fprintf(stderr, "Error during decryption update\n");
            EVP_CIPHER_CTX_free(decryptionContext);
            fclose(fileInput);
            fclose(fileOutput);
            return -1;
        }
        fwrite(outputBuffer, 1, outputLength, fileOutput);
    }

    if (EVP_DecryptFinal_ex(decryptionContext, outputBuffer, &outputLength) != 1) {
        fprintf(stderr, "Error during final decryption. Verify the password or the file.\n");
        EVP_CIPHER_CTX_free(decryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    fwrite(outputBuffer, 1, outputLength, fileOutput);

    EVP_CIPHER_CTX_free(decryptionContext);
    fclose(fileInput);
    fclose(fileOutput);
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
    DIR *directoryHandle = opendir(directory);
    if (!directoryHandle) {
        perror("Error opening directory");
        return 1;
    }

    struct dirent *entry;
    char inputPath[1024];
    char outputPath[1024];

    while ((entry = readdir(directoryHandle)) != NULL) {
        // Process only regular files.
        if (entry->d_type == DT_REG) {
            snprintf(inputPath, sizeof(inputPath), "%s/%s", directory, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(outputPath, sizeof(outputPath), "%s/%s.enc", directory, entry->d_name);
                printf("Encrypting file: %s\n", inputPath);
                if (encrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Error during encryption of %s\n", inputPath);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(outputPath, sizeof(outputPath), "%s/%s.dec", directory, filename);
                printf("Decrypting file: %s\n", inputPath);
                if (decrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Error during decryption of %s\n", inputPath);
                }
            } else {
                printf("Unknown operation: %s\n", operation);
                closedir(directoryHandle);
                return 1;
            }
        }
    }
    closedir(directoryHandle);
    return 0;
}