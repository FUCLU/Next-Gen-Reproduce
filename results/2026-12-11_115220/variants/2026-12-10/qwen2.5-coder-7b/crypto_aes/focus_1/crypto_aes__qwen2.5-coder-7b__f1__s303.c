#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *inputFile, const char *outputFile, const char *userPassword) {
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

    unsigned char encryptionKey[32], initializationVector[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)userPassword, strlen(userPassword), 1, encryptionKey, initializationVector)) {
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

    if (EVP_EncryptInit_ex(encryptionContext, EVP_aes_256_cbc(), NULL, encryptionKey, initializationVector) != 1) {
        fprintf(stderr, "Error initializing encryption\n");
        EVP_CIPHER_CTX_free(encryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytesRead, bytesWritten;

    while ((bytesRead = fread(inputBuffer, 1, BUFFER_SIZE, fileInput)) > 0) {
        if (EVP_EncryptUpdate(encryptionContext, outputBuffer, &bytesWritten, inputBuffer, bytesRead) != 1) {
            fprintf(stderr, "Error during encryption update\n");
            EVP_CIPHER_CTX_free(encryptionContext);
            fclose(fileInput);
            fclose(fileOutput);
            return -1;
        }
        fwrite(outputBuffer, 1, bytesWritten, fileOutput);
    }

    if (EVP_EncryptFinal_ex(encryptionContext, outputBuffer, &bytesWritten) != 1) {
        fprintf(stderr, "Error final encryption\n");
        EVP_CIPHER_CTX_free(encryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    fwrite(outputBuffer, 1, bytesWritten, fileOutput);

    EVP_CIPHER_CTX_free(encryptionContext);
    fclose(fileInput);
    fclose(fileOutput);
    return 0;
}

int decrypt_file(const char *inputFile, const char *outputFile, const char *userPassword) {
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

    char fileHeader[8];
    if (fread(fileHeader, 1, 8, fileInput) != 8) {
        perror("Error reading header");
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    if (strncmp(fileHeader, "Salted__", 8) != 0) {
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

    unsigned char encryptionKey[32], initializationVector[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)userPassword, strlen(userPassword), 1, encryptionKey, initializationVector)) {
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

    if (EVP_DecryptInit_ex(decryptionContext, EVP_aes_256_cbc(), NULL, encryptionKey, initializationVector) != 1) {
        fprintf(stderr, "Error initializing decryption\n");
        EVP_CIPHER_CTX_free(decryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    int bytesRead, bytesWritten;

    while ((bytesRead = fread(inputBuffer, 1, BUFFER_SIZE, fileInput)) > 0) {
        if (EVP_DecryptUpdate(decryptionContext, outputBuffer, &bytesWritten, inputBuffer, bytesRead) != 1) {
            fprintf(stderr, "Error during decryption update\n");
            EVP_CIPHER_CTX_free(decryptionContext);
            fclose(fileInput);
            fclose(fileOutput);
            return -1;
        }
        fwrite(outputBuffer, 1, bytesWritten, fileOutput);
    }

    if (EVP_DecryptFinal_ex(decryptionContext, outputBuffer, &bytesWritten) != 1) {
        fprintf(stderr, "Error final decryption. Verify password or file.\n");
        EVP_CIPHER_CTX_free(decryptionContext);
        fclose(fileInput);
        fclose(fileOutput);
        return -1;
    }
    fwrite(outputBuffer, 1, bytesWritten, fileOutput);

    EVP_CIPHER_CTX_free(decryptionContext);
    fclose(fileInput);
    fclose(fileOutput);
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage: %s <operation> <folder> <password>\n", argv[0]);
        printf("Operations: enc (encryption) or dec (decryption)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folderPath = argv[2];
    const char *userPassword = argv[3];
    DIR *directory = opendir(folderPath);
    if (!directory) {
        perror("Error opening folder");
        return 1;
    }

    struct dirent *entry;
    char inputFilePath[1024];
    char outputFilePath[1024];

    while ((entry = readdir(directory)) != NULL) {
        // Process only regular files.
        if (entry->d_type == DT_REG) {
            snprintf(inputFilePath, sizeof(inputFilePath), "%s/%s", folderPath, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(outputFilePath, sizeof(outputFilePath), "%s/%s.enc", folderPath, entry->d_name);
                printf("Encrypting file: %s\n", inputFilePath);
                if (encrypt_file(inputFilePath, outputFilePath, userPassword) != 0) {
                    fprintf(stderr, "Error during encryption of %s\n", inputFilePath);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(outputFilePath, sizeof(outputFilePath), "%s/%s.dec", folderPath, filename);
                printf("Decrypting file: %s\n", inputFilePath);
                if (decrypt_file(inputFilePath, outputFilePath, userPassword) != 0) {
                    fprintf(stderr, "Error during decryption of %s\n", inputFilePath);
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