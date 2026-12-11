#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int key;
    char payload[DATA_SIZE];
    int in_use;
} Record;

Record inventory[MAX_ITEMS];

enum MethodKind { MK_GET, MK_POST, MK_PUT, MK_DELETE, MK_OTHER };
enum UrlKind { UK_ITEMS, UK_ITEM_ID, UK_OTHER };

static inline void init_inventory(void) {
    int n = 0;
    while (n < MAX_ITEMS) {
        inventory[n].in_use = 0;
        n++;
    }
}

static inline int locate_record(int key) {
    int pos = 0;
    while (pos < MAX_ITEMS) {
        if (inventory[pos].in_use && inventory[pos].key == key)
            return pos;
        pos++;
    }
    return -1;
}

static inline int insert_record(int key, const char *payload) {
    if (locate_record(key) != -1)
        return -1;
    int pos = 0;
    while (pos < MAX_ITEMS) {
        if (!inventory[pos].in_use) {
            inventory[pos].key = key;
            strncpy(inventory[pos].payload, payload, DATA_SIZE - 1);
            inventory[pos].payload[DATA_SIZE - 1] = '\0';
            inventory[pos].in_use = 1;
            return 0;
        }
        pos++;
    }
    return -2;
}

static inline const char* fetch_record_payload(int key) {
    int pos = locate_record(key);
    if (pos != -1)
        return inventory[pos].payload;
    return NULL;
}

static inline int update_record(int key, const char *payload) {
    int pos = locate_record(key);
    if (pos == -1)
        return -1;
    strncpy(inventory[pos].payload, payload, DATA_SIZE - 1);
    inventory[pos].payload[DATA_SIZE - 1] = '\0';
    return 0;
}

static inline int delete_record(int key) {
    int pos = locate_record(key);
    if (pos == -1)
        return -1;
    inventory[pos].in_use = 0;
    return 0;
}

static inline void format_inventory(char *out, size_t out_size) {
    snprintf(out, out_size, "Items:\n");
    int pos = 0;
    while (pos < MAX_ITEMS) {
        if (inventory[pos].in_use) {
            char row[300];
            snprintf(row, sizeof(row), "ID: %d, Data: %s\n", inventory[pos].key, inventory[pos].payload);
            strncat(out, row, out_size - strlen(out) - 1);
        }
        pos++;
    }
}

static inline enum MethodKind get_method_kind(const char *m) {
    if (strcmp(m, "GET") == 0) return MK_GET;
    if (strcmp(m, "POST") == 0) return MK_POST;
    if (strcmp(m, "PUT") == 0) return MK_PUT;
    if (strcmp(m, "DELETE") == 0) return MK_DELETE;
    return MK_OTHER;
}

static inline enum UrlKind get_url_kind(const char *u) {
    if (strcmp(u, "/items") == 0) return UK_ITEMS;
    if (strncmp(u, "/items/", 7) == 0) return UK_ITEM_ID;
    return UK_OTHER;
}

struct ConnInfo {
    char *body;
    size_t len;
};

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *path, const char *verb,
                                       const char *ver, const char *chunk,
                                       size_t *chunk_size, void **ctx) {
    if (*ctx == NULL) {
        struct ConnInfo *ci = malloc(sizeof(struct ConnInfo));
        if (ci == NULL) {
            return MHD_NO;
        }
        ci->body = NULL;
        ci->len = 0;
        *ctx = ci;
        return MHD_YES;
    }

    struct ConnInfo *ci = *ctx;

    if (*chunk_size != 0) {
        size_t total = ci->len + *chunk_size;
        char *grown = realloc(ci->body, total + 1);
        if (grown == NULL) {
            free(ci->body);
            free(ci);
            *ctx = NULL;
            return MHD_NO;
        }
        memcpy(grown + ci->len, chunk, *chunk_size);
        grown[total] = '\0';
        ci->body = grown;
        ci->len = total;
        *chunk_size = 0;
        return MHD_YES;
    }

    char reply[1024] = "";
    int http_status = MHD_HTTP_OK;

    enum MethodKind mk = get_method_kind(verb);
    enum UrlKind uk = get_url_kind(path);

    switch (mk) {
        case MK_GET:
            switch (uk) {
                case UK_ITEMS:
                    format_inventory(reply, sizeof(reply));
                    break;
                case UK_ITEM_ID: {
                    int item_id = atoi(path + 7);
                    const char *item_data = fetch_record_payload(item_id);
                    if (item_data) {
                        snprintf(reply, sizeof(reply), "ID: %d, Data: %s", item_id, item_data);
                        printf("Processing request for item %d\n", item_id);
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                        printf("Item %d not found\n", item_id);
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    http_status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case MK_POST:
            switch (uk) {
                case UK_ITEMS:
                    if (ci->body == NULL) {
                        snprintf(reply, sizeof(reply), "Invalid data");
                        http_status = MHD_HTTP_BAD_REQUEST;
                        printf("Invalid data\n");
                    } else {
                        char *id_field = strstr(ci->body, "id=");
                        char *data_field = strstr(ci->body, "data=");
                        if (id_field && data_field) {
                            int item_id = atoi(id_field + 3);
                            data_field = data_field + 5;
                            int add_res = insert_record(item_id, data_field);
                            switch (add_res) {
                                case 0:
                                    snprintf(reply, sizeof(reply), "Item added");
                                    break;
                                case -1:
                                    snprintf(reply, sizeof(reply), "Item already exists");
                                    http_status = MHD_HTTP_BAD_REQUEST;
                                    break;
                                default:
                                    snprintf(reply, sizeof(reply), "Store full");
                                    http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                                    break;
                            }
                        } else {
                            snprintf(reply, sizeof(reply), "Invalid data");
                            http_status = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    http_status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case MK_PUT:
            switch (uk) {
                case UK_ITEM_ID: {
                    int item_id = atoi(path + 7);
                    if (ci->body == NULL) {
                        snprintf(reply, sizeof(reply), "Invalid data");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        char *data_field = strstr(ci->body, "data=");
                        if (data_field) {
                            data_field = data_field + 5;
                            int upd_res = update_record(item_id, data_field);
                            if (upd_res == 0) {
                                snprintf(reply, sizeof(reply), "Item updated");
                            } else {
                                snprintf(reply, sizeof(reply), "Item not found");
                                http_status = MHD_HTTP_NOT_FOUND;
                            }
                        } else {
                            snprintf(reply, sizeof(reply), "Invalid data");
                            http_status = MHD_HTTP_BAD_REQUEST;
                        }
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    http_status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case MK_DELETE:
            switch (uk) {
                case UK_ITEM_ID: {
                    int item_id = atoi(path + 7);
                    int del_res = delete_record(item_id);
                    if (del_res == 0) {
                        snprintf(reply, sizeof(reply), "Item deleted");
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    http_status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        default:
            snprintf(reply, sizeof(reply), "Method not allowed");
            http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
            break;
    }

    struct MHD_Response *resp = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int queued = MHD_queue_response(connection, http_status, resp);
    MHD_destroy_response(resp);

    if (ci->body) {
        free(ci->body);
    }
    free(ci);
    *ctx = NULL;
    return queued;
}

int main(void) {
    init_inventory();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(daemon);
    return 0;
}