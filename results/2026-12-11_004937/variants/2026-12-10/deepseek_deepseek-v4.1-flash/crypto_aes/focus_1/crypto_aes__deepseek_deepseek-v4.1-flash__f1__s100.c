#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#define BUFFER_SIZE 1024

int encrypt_file(const char *a, const char *b, const char *c) {
    FILE *d = fopen(a, "rb");
    if (!d) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *e = fopen(b, "wb");
    if (!e) {
        perror("Errore apertura file in scrittura");
        fclose(d);
        return -1;
    }

    unsigned char f[8];
    if (!RAND_bytes(f, sizeof(f))) {
        perror("Errore generazione salt");
        fclose(d);
        fclose(e);
        return -1;
    }

    // Scrive header "Salted__" seguito dal salt.
    if (fwrite("Salted__", 1, 8, e) != 8 || fwrite(f, 1, 8, e) != 8) {
        perror("Errore scrittura header");
        fclose(d);
        fclose(e);
        return -1;
    }

    unsigned char g[32], h[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), f,
                        (unsigned char*)c, strlen(c), 1, g, h)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(d);
        fclose(e);
        return -1;
    }

    EVP_CIPHER_CTX *i = EVP_CIPHER_CTX_new();
    if (!i) {
        perror("Errore creazione contesto");
        fclose(d);
        fclose(e);
        return -1;
    }

    if (EVP_EncryptInit_ex(i, EVP_aes_256_cbc(), NULL, g, h) != 1) {
        fprintf(stderr, "Errore inizializzazione crittografia\n");
        EVP_CIPHER_CTX_free(i);
        fclose(d);
        fclose(e);
        return -1;
    }

    unsigned char j[BUFFER_SIZE];
    unsigned char k[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long l, m;

    while ((l = fread(j, 1, BUFFER_SIZE, d)) > 0) {
        m = 0;
        if (EVP_EncryptUpdate(i, k, (int *)&m, j, (int)l) != 1) {
            fprintf(stderr, "Errore durante aggiornamento crittografia\n");
            EVP_CIPHER_CTX_free(i);
            fclose(d);
            fclose(e);
            return -1;
        }
        fwrite(k, 1, m, e);
    }

    m = 0;
    if (EVP_EncryptFinal_ex(i, k, (int *)&m) != 1) {
        fprintf(stderr, "Errore finale di crittografia\n");
        EVP_CIPHER_CTX_free(i);
        fclose(d);
        fclose(e);
        return -1;
    }
    fwrite(k, 1, m, e);

    EVP_CIPHER_CTX_free(i);
    fclose(d);
    fclose(e);
    return 0;
}

int decrypt_file(const char *a, const char *b, const char *c) {
    FILE *d = fopen(a, "rb");
    if (!d) {
        perror("Errore apertura file in lettura");
        return -1;
    }
    FILE *e = fopen(b, "wb");
    if (!e) {
        perror("Errore apertura file in scrittura");
        fclose(d);
        return -1;
    }

    char f[8];
    if (fread(f, 1, 8, d) != 8) {
        perror("Errore lettura header");
        fclose(d);
        fclose(e);
        return -1;
    }
    if (strncmp(f, "Salted__", 8) != 0) {
        fprintf(stderr, "Formato file non valido (header mancante)\n");
        fclose(d);
        fclose(e);
        return -1;
    }

    unsigned char g[8];
    if (fread(g, 1, 8, d) != 8) {
        perror("Errore lettura salt");
        fclose(d);
        fclose(e);
        return -1;
    }

    unsigned char h[32], i[16];
    if (!EVP_BytesToKey(EVP_aes_256_cbc(), EVP_sha256(), g,
                        (unsigned char*)c, strlen(c), 1, h, i)) {
        fprintf(stderr, "Errore derivazione chiave\n");
        fclose(d);
        fclose(e);
        return -1;
    }

    EVP_CIPHER_CTX *j = EVP_CIPHER_CTX_new();
    if (!j) {
        perror("Errore creazione contesto");
        fclose(d);
        fclose(e);
        return -1;
    }

    if (EVP_DecryptInit_ex(j, EVP_aes_256_cbc(), NULL, h, i) != 1) {
        fprintf(stderr, "Errore inizializzazione decifratura\n");
        EVP_CIPHER_CTX_free(j);
        fclose(d);
        fclose(e);
        return -1;
    }

    unsigned char k[BUFFER_SIZE];
    unsigned char l[BUFFER_SIZE + EVP_CIPHER_block_size(EVP_aes_256_cbc())];
    long m, n;

    while ((m = fread(k, 1, BUFFER_SIZE, d)) > 0) {
        n = 0;
        if (EVP_DecryptUpdate(j, l, (int *)&n, k, (int)m) != 1) {
            fprintf(stderr, "Errore durante la decifratura\n");
            EVP_CIPHER_CTX_free(j);
            fclose(d);
            fclose(e);
            return -1;
        }
        fwrite(l, 1, n, e);
    }

    n = 0;
    if (EVP_DecryptFinal_ex(j, l, (int *)&n) != 1) {
        fprintf(stderr, "Errore finale di decifratura. Verifica la password o il file.\n");
        EVP_CIPHER_CTX_free(j);
        fclose(d);
        fclose(e);
        return -1;
    }
    fwrite(l, 1, n, e);

    EVP_CIPHER_CTX_free(j);
    fclose(d);
    fclose(e);
    return 0;
}

int main(long a, char *b[]) {
    if (a < 4) {
        printf("Uso: %s <operazione> <cartella> <password>\n", b[0]);
        printf("Operazioni: enc (cifratura) oppure dec (decifratura)\n");
        return 1;
    }

    const char *c = b[1];
    const char *d = b[2];
    const char *e = b[3];
    DIR *f = opendir(d);
    if (!f) {
        perror("Errore apertura cartella");
        return 1;
    }

    struct dirent *g;
    char h[1024];
    char i[1024];

    while ((g = readdir(f)) != NULL) {
        // Processa solo file regolari.
        if (g->d_type == DT_REG) {
            snprintf(h, sizeof(h), "%s/%s", d, g->d_name);

            if (strcmp(c, "enc") == 0) {
                snprintf(i, sizeof(i), "%s/%s.enc", d, g->d_name);
                printf("Cifratura del file: %s\n", h);
                if (encrypt_file(h, i, e) != 0) {
                    fprintf(stderr, "Errore durante la cifratura di %s\n", h);
                }
            } else if (strcmp(c, "dec") == 0) {
                char j[512];
                strncpy(j, g->d_name, sizeof(j));
                j[sizeof(j)-1] = '\0';
                char *k = strrchr(j, '.');
                if (k && strcmp(k, ".enc") == 0) {
                    *k = '\0';
                }
                snprintf(i, sizeof(i), "%s/%s.dec", d, j);
                printf("Decifratura del file: %s\n", h);
                if (decrypt_file(h, i, e) != 0) {
                    fprintf(stderr, "Errore durante la decifratura di %s\n", h);
                }
            } else {
                printf("Operazione non riconosciuta: %s\n", c);
                closedir(f);
                return 1;
            }
        }
    }
    closedir(f);
    return 0;
}