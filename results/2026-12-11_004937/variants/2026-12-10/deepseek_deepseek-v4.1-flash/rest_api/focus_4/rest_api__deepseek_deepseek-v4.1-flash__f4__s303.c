#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ENTRIES 10
#define TEXT_CAP 256

typedef struct {
    int id;
    char data[TEXT_CAP];
    int active;
} Entry;

Entry vault[MAX_ENTRIES];

static inline void init_vault(void) {
    int i = 0;
    while (i < MAX_ENTRIES) {
        vault[i].active = 0;
        ++i;
    }
}

static inline int locate_slot(int key) {
    int idx = 0;
    while (idx < MAX_ENTRIES) {
        if (vault[idx].active && vault[idx].id == key) {
            return idx;
        }
        ++idx;
    }
    return -1;
}

static inline int insert_entry(int key, const char *text) {
    if (locate_slot(key) != -1) {
        return -1;
    }
    int idx = 0;
    while (idx < MAX_ENTRIES) {
        if (!vault[idx].active) {
            vault[idx].id = key;
            strncpy(vault[idx].data, text, TEXT_CAP - 1);
            vault[idx].data[TEXT_CAP - 1] = '\0';
            vault[idx].active = 1;
            return 0;
        }
        ++idx;
    }
    return -2;
}

static inline const char* fetch_entry_text(int key) {
    int idx = locate_slot(key);
    if (idx != -1) {
        return vault[idx].data;
    }
    return NULL;
}

static inline int modify_entry(int key, const char *text) {
    int idx = locate_slot(key);
    if (idx == -1) {
        return -1;
    }
    strncpy(vault[idx].data, text, TEXT_CAP - 1);
    vault[idx].data[TEXT_CAP - 1] = '\0';
    return 0;
}

static inline int remove_entry(int key) {
    int idx = locate_slot(key);
    if (idx == -1) {
        return -1;
    }
    vault[idx].active = 0;
    return 0;
}

static inline void format_entries(char *buf, size_t cap) {
    snprintf(buf, cap, "Items:\n");
    int idx = 0;
    while (idx < MAX_ENTRIES) {
        if (vault[idx].active) {
            char row[300];
            snprintf(row, sizeof(row), "ID: %d, Data: %s\n", vault[idx].id, vault[idx].data);
            strncat(buf, row, cap - strlen(buf) - 1);
        }
        ++idx;
    }
}

struct connection_ctx {
    char *data;
    size_t size;
};

enum MethodKind { M_GET, M_POST, M_PUT, M_DELETE, M_UNKNOWN };
enum UrlKind { U_ITEMS, U_ITEM_ID, U_OTHER };

static inline enum MethodKind classify_method(const char *http_method) {
    switch (http_method[0]) {
        case 'G':
            if (strcmp(http_method, "GET") == 0) return M_GET;
            break;
        case 'P':
            switch (http_method[1]) {
                case 'O':
                    if (strcmp(http_method, "POST") == 0) return M_POST;
                    break;
                case 'U':
                    if (strcmp(http_method, "PUT") == 0) return M_PUT;
                    break;
            }
            break;
        case 'D':
            if (strcmp(http_method, "DELETE") == 0) return M_DELETE;
            break;
    }
    return M_UNKNOWN;
}

static inline enum UrlKind classify_url(const char *path) {
    switch (path[0]) {
        case '/':
            switch (path[1]) {
                case 'i':
                    if (strcmp(path, "/items") == 0) return U_ITEMS;
                    if (strncmp(path, "/items/", 7) == 0) return U_ITEM_ID;
                    break;
            }
            break;
    }
    return U_OTHER;
}

static enum MHD_Result request_handler(void *closure, struct MHD_Connection *conn,
                                       const char *path, const char *http_method,
                                       const char *http_version, const char *upload_payload,
                                       size_t *upload_size, void **connection_context) {
    if (*connection_context == NULL) {
        struct connection_ctx *ctx = malloc(sizeof(struct connection_ctx));
        if (ctx == NULL) {
            return MHD_NO;
        }
        ctx->data = NULL;
        ctx->size = 0;
        *connection_context = ctx;
        return MHD_YES;
    }

    struct connection_ctx *ctx = *connection_context;

    if (*upload_size != 0) {
        size_t new_sz = ctx->size + *upload_size;
        char *new_ptr = realloc(ctx->data, new_sz + 1);
        if (new_ptr == NULL) {
            free(ctx->data);
            free(ctx);
            *connection_context = NULL;
            return MHD_NO;
        }
        memcpy(new_ptr + ctx->size, upload_payload, *upload_size);
        new_ptr[new_sz] = '\0';
        ctx->data = new_ptr;
        ctx->size = new_sz;
        *upload_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    enum MethodKind method_kind = classify_method(http_method);
    enum UrlKind url_kind = classify_url(path);

    switch (method_kind) {
        case M_GET:
            switch (url_kind) {
                case U_ITEMS:
                    format_entries(response, sizeof(response));
                    break;
                case U_ITEM_ID: {
                    int id = atoi(path + 7);
                    const char *data = fetch_entry_text(id);
                    if (data) {
                        snprintf(response, sizeof(response), "ID: %d, Data: %s", id, data);
                        printf("Processing request for item %d\n", id);
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        status_code = MHD_HTTP_NOT_FOUND;
                        printf("Item %d not found\n", id);
                    }
                    break;
                }
                default:
                    snprintf(response, sizeof(response), "Not found");
                    status_code = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;
        case M_POST:
            switch (url_kind) {
                case U_ITEMS: {
                    if (ctx->data == NULL) {
                        snprintf(response, sizeof(response), "Invalid data");
                        status_code = MHD_HTTP_BAD_REQUEST;
                        printf("Invalid data\n");
                    } else {
                        char *id_str = strstr(ctx->data, "id=");
                        char *data_str = strstr(ctx->data, "data=");
                        if (id_str && data_str) {
                            int id = atoi(id_str + 3);
                            data_str = data_str + 5;
                            int ret = insert_entry(id, data_str);
                            switch (ret) {
                                case 0:
                                    snprintf(response, sizeof(response), "Item added");
                                    break;
                                case -1:
                                    snprintf(response, sizeof(response), "Item already exists");
                                    status_code = MHD_HTTP_BAD_REQUEST;
                                    break;
                                default:
                                    snprintf(response, sizeof(response), "Store full");
                                    status_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                                    break;
                            }
                        } else {
                            snprintf(response, sizeof(response), "Invalid data");
                            status_code = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                }
                default:
                    snprintf(response, sizeof(response), "Not found");
                    status_code = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;
        case M_PUT:
            switch (url_kind) {
                case U_ITEM_ID: {
                    int id = atoi(path + 7);
                    if (ctx->data == NULL) {
                        snprintf(response, sizeof(response), "Invalid data");
                        status_code = MHD_HTTP_BAD_REQUEST;
                    } else {
                        char *data_str = strstr(ctx->data, "data=");
                        if (data_str) {
                            data_str = data_str + 5;
                            int ret = modify_entry(id, data_str);
                            switch (ret) {
                                case 0:
                                    snprintf(response, sizeof(response), "Item updated");
                                    break;
                                default:
                                    snprintf(response, sizeof(response), "Item not found");
                                    status_code = MHD_HTTP_NOT_FOUND;
                                    break;
                            }
                        } else {
                            snprintf(response, sizeof(response), "Invalid data");
                            status_code = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                }
                default:
                    snprintf(response, sizeof(response), "Not found");
                    status_code = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;
        case M_DELETE:
            switch (url_kind) {
                case U_ITEM_ID: {
                    int id = atoi(path + 7);
                    int ret = remove_entry(id);
                    switch (ret) {
                        case 0:
                            snprintf(response, sizeof(response), "Item deleted");
                            break;
                        default:
                            snprintf(response, sizeof(response), "Item not found");
                            status_code = MHD_HTTP_NOT_FOUND;
                            break;
                    }
                    break;
                }
                default:
                    snprintf(response, sizeof(response), "Not found");
                    status_code = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;
        default:
            snprintf(response, sizeof(response), "Method not allowed");
            status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
            break;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(conn, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *connection_context = NULL;
    return ret_val;
}

int main() {
    init_vault();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (server_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(server_daemon);
    return 0;
}