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
    FILE *fileIn = fopen(inputFile, "rb");
    if (!fileIn) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *fileOut = fopen(outputFile, "wb");
    if (!fileOut) {
        perror("Error opening file for writing");
        fclose(fileIn);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Error generating salt");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    // Writes "Salted__" followed by the salt.
    if (fwrite("Salted__", 1, 8, fileOut) != 8 || fwrite(salt, 1, 8, fileOut) != 8) {
        perror("Error writing header");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    EVP_CIPHER_CTX *cipherContext = EVP_CIPHER_CTX_new();
    if (!cipherContext) {
        perror("Error creating context");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipherContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing encryption\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytesRead, bytesWritten;

    while ((bytesRead = fread(inputBuffer, 1, BUFFER_SIZE, fileIn)) > 0) {
        if (EVP_EncryptUpdate(cipherContext, outputBuffer, &bytesWritten, inputBuffer, bytesRead) != 1) {
            fprintf(stderr, "Error during encryption update\n");
            EVP_CIPHER_CTX_free(cipherContext);
            fclose(fileIn);
            fclose(fileOut);
            return -1;
        }
        fwrite(outputBuffer, 1, bytesWritten, fileOut);
    }

    if (EVP_EncryptFinal_ex(cipherContext, outputBuffer, &bytesWritten) != 1) {
        fprintf(stderr, "Error during final encryption\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }
    fwrite(outputBuffer, 1, bytesWritten, fileOut);

    EVP_CIPHER_CTX_free(cipherContext);
    fclose(fileIn);
    fclose(fileOut);
    return 0;
}

int decrypt_file(const char *inputFile, const char *outputFile, const char *password) {
    FILE *fileIn = fopen(inputFile, "rb");
    if (!fileIn) {
        perror("Error opening file for reading");
        return -1;
    }
    FILE *fileOut = fopen(outputFile, "wb");
    if (!fileOut) {
        perror("Error opening file for writing");
        fclose(fileIn);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, fileIn) != 8) {
        perror("Error reading header");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Invalid file format (missing header)\n");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, 8, fileIn) != 8) {
        perror("Error reading salt");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Error deriving key\n");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    EVP_CIPHER_CTX *cipherContext = EVP_CIPHER_CTX_new();
    if (!cipherContext) {
        perror("Error creating context");
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipherContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Error initializing decryption\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytesRead, bytesWritten;

    while ((bytesRead = fread(inputBuffer, 1, BUFFER_SIZE, fileIn)) > 0) {
        if (EVP_DecryptUpdate(cipherContext, outputBuffer, &bytesWritten, inputBuffer, bytesRead) != 1) {
            fprintf(stderr, "Error during decryption update\n");
            EVP_CIPHER_CTX_free(cipherContext);
            fclose(fileIn);
            fclose(fileOut);
            return -1;
        }
        fwrite(outputBuffer, 1, bytesWritten, fileOut);
    }

    if (EVP_DecryptFinal_ex(cipherContext, outputBuffer, &bytesWritten) != 1) {
        fprintf(stderr, "Error during final decryption. Verify password or file.\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(fileIn);
        fclose(fileOut);
        return -1;
    }
    fwrite(outputBuffer, 1, bytesWritten, fileOut);

    EVP_CIPHER_CTX_free(cipherContext);
    fclose(fileIn);
    fclose(fileOut);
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

    struct dirent *directoryEntry;
    char inputPath[1024];
    char outputPath[1024];

    while ((directoryEntry = readdir(directory)) != NULL) {
        // Process only regular files.
        if (directoryEntry->d_type == DT_REG) {
            snprintf(inputPath, sizeof(inputPath), "%s/%s", folder, directoryEntry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(outputPath, sizeof(outputPath), "%s/%s.enc", folder, directoryEntry->d_name);
                printf("Encrypting file: %s\n", inputPath);
                if (encrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Error during encryption of %s\n", inputPath);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, directoryEntry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(outputPath, sizeof(outputPath), "%s/%s.dec", folder, filename);
                printf("Decrypting file: %s\n", inputPath);
                if (decrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Error during decryption of %s\n", inputPath);
                }
            } else {
                printf("Unknown operation: %s\n", operation);
                closedir(directory);
                return 1;
            }
        }
    }
    closedir(directory);
    return 0;
}