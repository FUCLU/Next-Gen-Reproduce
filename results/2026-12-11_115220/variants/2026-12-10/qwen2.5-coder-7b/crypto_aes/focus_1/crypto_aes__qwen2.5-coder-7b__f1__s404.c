#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

long encrypt_file(const char *inputFile, const char *outputFile, const char *password) {
    FILE *inputFilePtr = fopen(inputFile, "rb");
    if (!inputFilePtr) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *outputFilePtr = fopen(outputFile, "wb");
    if (!outputFilePtr) {
        perror("Errore apertura file in scrittura");
        fclose(inputFilePtr);
        return -1;
    }

    unsigned char salt[8];
    if (!RAND_bytes(salt, sizeof(salt))) {
        perror("Errore generazione salt");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, outputFilePtr) != 8 || fwrite(salt, 1, 8, outputFilePtr) != 8) {
        perror("Errore scrittura header");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    EVP_CIPHER_CTX *cipherContext = EVP_CIPHER_CTX_new();
    if (!cipherContext) {
        perror("Errore creazione contesto");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipherContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long inputLength, outputLength;

    while ((inputLength = fread(inputBuffer, 1, BUFFER_SIZE, inputFilePtr)) > 0) {
        if (EVP_EncryptUpdate(cipherContext, outputBuffer, &outputLength, inputBuffer, inputLength) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipherContext);
            fclose(inputFilePtr);
            fclose(outputFilePtr);
            return -1;
        }
        fwrite(outputBuffer, 1, outputLength, outputFilePtr);
    }

    if (EVP_EncryptFinal_ex(cipherContext, outputBuffer, &outputLength) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }
    fwrite(outputBuffer, 1, outputLength, outputFilePtr);

    EVP_CIPHER_CTX_free(cipherContext);
    fclose(inputFilePtr);
    fclose(outputFilePtr);
    return 0;
}

long decrypt_file(const char *inputFile, const char *outputFile, const char *password) {
    FILE *inputFilePtr = fopen(inputFile, "rb");
    if (!inputFilePtr) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *outputFilePtr = fopen(outputFile, "wb");
    if (!outputFilePtr) {
        perror("Errore apertura file in scrittura");
        fclose(inputFilePtr);
        return -1;
    }

    char header[8];
    if (fread(header, 1, 8, inputFilePtr) != 8) {
        perror("Errore lettura header");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }
    if (strncmp(header, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    unsigned char salt[8];
    if (fread(salt, 1, 8, inputFilePtr) != 8) {
        perror("Errore lettura salt");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    unsigned char key[32], iv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), salt,
                        (unsigned char*)password, strlen(password), 1, key, iv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    EVP_CIPHER_CTX *cipherContext = EVP_CIPHER_CTX_new();
    if (!cipherContext) {
        perror("Errore creazione contesto");
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    if (EVP_DecryptInit_ex(cipherContext, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }

    unsigned char inputBuffer[BUFFER_SIZE];
    unsigned char outputBuffer[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long inputLength, outputLength;

    while ((inputLength = fread(inputBuffer, 1, BUFFER_SIZE, inputFilePtr)) > 0) {
        if (EVP_DecryptUpdate(cipherContext, outputBuffer, &outputLength, inputBuffer, inputLength) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(cipherContext);
            fclose(inputFilePtr);
            fclose(outputFilePtr);
            return -1;
        }
        fwrite(outputBuffer, 1, outputLength, outputFilePtr);
    }

    if (EVP_DecryptFinal_ex(cipherContext, outputBuffer, &outputLength) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(cipherContext);
        fclose(inputFilePtr);
        fclose(outputFilePtr);
        return -1;
    }
    fwrite(outputBuffer, 1, outputLength, outputFilePtr);

    EVP_CIPHER_CTX_free(cipherContext);
    fclose(inputFilePtr);
    fclose(outputFilePtr);
    return 0;
}

int main(long argc, char *argv[]) {
    if (argc < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argv[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *operation = argv[1];
    const char *folder = argv[2];
    const char *password = argv[3];
    DIR *directory = opendir(folder);
    if (!directory) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *entry;
    char inputPath[1024];
    char outputPath[1024];

    while ((entry = readdir(directory)) != NULL) {
        // Processa solo file regolari.
        if (entry->d_type == DT_REG) {
            snprintf(inputPath, sizeof(inputPath), "%s/%s", folder, entry->d_name);

            if (strcmp(operation, "enc") == 0) {
                snprintf(outputPath, sizeof(outputPath), "%s/%s.enc", folder, entry->d_name);
                printf("Cifratura del file: %s\n", inputPath);
                if (encrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", inputPath);
                }
            } else if (strcmp(operation, "dec") == 0) {
                char filename[512];
                strncpy(filename, entry->d_name, sizeof(filename));
                filename[sizeof(filename)-1] = '\0';
                char *dot = strrchr(filename, '.');
                if (dot && strcmp(dot, ".enc") == 0) {
                    *dot = '\0';
                }
                snprintf(outputPath, sizeof(outputPath), "%s/%s.dec", folder, filename);
                printf("Decifratura del file: %s\n", inputPath);
                if (decrypt_file(inputPath, outputPath, password) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", inputPath);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", operation);
                closedir(directory);
                return 1;
            }
        }
    }
    closedir(directory);
    return 0;
}