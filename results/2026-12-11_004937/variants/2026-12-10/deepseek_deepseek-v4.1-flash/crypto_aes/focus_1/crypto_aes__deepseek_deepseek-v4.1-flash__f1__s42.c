#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *srcName, const char *dstName, const char *passPhrase) {
    FILE *srcFile = fopen(srcName, "rb");
    if (!srcFile) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *dstFile = fopen(dstName, "wb");
    if (!dstFile) {
        perror("Errore apertura file in scrittura");
        fclose(srcFile);
        return -1;
    }

    unsigned char saltBytes[8];
    if (!RAND_bytes(saltBytes, sizeof(saltBytes))) {
        perror("Errore generazione salt");
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }

    if (fwrite("Salted__", 1, 8, dstFile) != 8 || fwrite(saltBytes, 1, 8, dstFile) != 8) {
        perror("Errore scrittura header");
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }

    unsigned char cryptoKey[32], initVec[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), saltBytes,
                        (unsigned char*)passPhrase, strlen(passPhrase), 1, cryptoKey, initVec)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }

    EVP_CIPHER_CTX *cipherCtx = EVP_CIPHER_CTX_new();
    if (!cipherCtx) {
        perror("Errore creazione contesto");
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }

    if (EVP_EncryptInit_ex(cipherCtx, EVP_aes_256_cbc(), NULL, cryptoKey, initVec) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(cipherCtx);
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }

    unsigned char readBuf[BUFFER_SIZE];
    unsigned char writeBuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long readLen, writeLen;
    int apiWriteLen;

    while ((readLen = fread(readBuf, 1, BUFFER_SIZE, srcFile)) > 0) {
        if (EVP_EncryptUpdate(cipherCtx, writeBuf, &apiWriteLen, readBuf, (int)readLen) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(cipherCtx);
            fclose(srcFile);
            fclose(dstFile);
            return -1;
        }
        writeLen = apiWriteLen;
        fwrite(writeBuf, 1, writeLen, dstFile);
    }

    if (EVP_EncryptFinal_ex(cipherCtx, writeBuf, &apiWriteLen) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(cipherCtx);
        fclose(srcFile);
        fclose(dstFile);
        return -1;
    }
    writeLen = apiWriteLen;
    fwrite(writeBuf, 1, writeLen, dstFile);

    EVP_CIPHER_CTX_free(cipherCtx);
    fclose(srcFile);
    fclose(dstFile);
    return 0;
}

int decrypt_file(const char *encName, const char *decName, const char *secret) {
    FILE *encFile = fopen(encName, "rb");
    if (!encFile) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *decFile = fopen(decName, "wb");
    if (!decFile) {
        perror("Errore apertura file in scrittura");
        fclose(encFile);
        return -1;
    }

    char magicHeader[8];
    if (fread(magicHeader, 1, 8, encFile) != 8) {
        perror("Errore lettura header");
        fclose(encFile);
        fclose(decFile);
        return -1;
    }
    if (strncmp(magicHeader, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(encFile);
        fclose(decFile);
        return -1;
    }

    unsigned char saltData[8];
    if (fread(saltData, 1, 8, encFile) != 8) {
        perror("Errore lettura salt");
        fclose(encFile);
        fclose(decFile);
        return -1;
    }

    unsigned char aesKey[32], aesIv[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), saltData,
                        (unsigned char*)secret, strlen(secret), 1, aesKey, aesIv)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(encFile);
        fclose(decFile);
        return -1;
    }

    EVP_CIPHER_CTX *decryptCtx = EVP_CIPHER_CTX_new();
    if (!decryptCtx) {
        perror("Errore creazione contesto");
        fclose(encFile);
        fclose(decFile);
        return -1;
    }

    if (EVP_DecryptInit_ex(decryptCtx, EVP_aes_256_cbc(), NULL, aesKey, aesIv) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(decryptCtx);
        fclose(encFile);
        fclose(decFile);
        return -1;
    }

    unsigned char cipherBuf[BUFFER_SIZE];
    unsigned char plainBuf[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long cipherLen, plainLen;
    int apiPlainLen;

    while ((cipherLen = fread(cipherBuf, 1, BUFFER_SIZE, encFile)) > 0) {
        if (EVP_DecryptUpdate(decryptCtx, plainBuf, &apiPlainLen, cipherBuf, (int)cipherLen) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(decryptCtx);
            fclose(encFile);
            fclose(decFile);
            return -1;
        }
        plainLen = apiPlainLen;
        fwrite(plainBuf, 1, plainLen, decFile);
    }

    if (EVP_DecryptFinal_ex(decryptCtx, plainBuf, &apiPlainLen) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(decryptCtx);
        fclose(encFile);
        fclose(decFile);
        return -1;
    }
    plainLen = apiPlainLen;
    fwrite(plainBuf, 1, plainLen, decFile);

    EVP_CIPHER_CTX_free(decryptCtx);
    fclose(encFile);
    fclose(decFile);
    return 0;
}

int main(int argCount, char *argValues[]) {
    if (argCount < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", argValues[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *mode = argValues[1];
    const char *dirPath = argValues[2];
    const char *pass = argValues[3];
    DIR *dirStream = opendir(dirPath);
    if (!dirStream) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *dirEntry;
    char fullInput[1024];
    char fullOutput[1024];

    while ((dirEntry = readdir(dirStream)) != NULL) {
        if (dirEntry->d_type == DT_REG) {
            snprintf(fullInput, sizeof(fullInput), "%s/%s", dirPath, dirEntry->d_name);

            if (strcmp(mode, "enc") == 0) {
                snprintf(fullOutput, sizeof(fullOutput), "%s/%s.enc", dirPath, dirEntry->d_name);
                printf("Cifratura del file: %s\n", fullInput);
                if (encrypt_file(fullInput, fullOutput, pass) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", fullInput);
                }
            } else if (strcmp(mode, "dec") == 0) {
                char baseName[512];
                strncpy(baseName, dirEntry->d_name, sizeof(baseName));
                baseName[sizeof(baseName)-1] = '\0';
                char *extPos = strrchr(baseName, '.');
                if (extPos && strcmp(extPos, ".enc") == 0) {
                    *extPos = '\0';
                }
                snprintf(fullOutput, sizeof(fullOutput), "%s/%s.dec", dirPath, baseName);
                printf("Decifratura del file: %s\n", fullInput);
                if (decrypt_file(fullInput, fullOutput, pass) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", fullInput);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", mode);
                closedir(dirStream);
                return 1;
            }
        }
    }
    closedir(dirStream);
    return 0;
}