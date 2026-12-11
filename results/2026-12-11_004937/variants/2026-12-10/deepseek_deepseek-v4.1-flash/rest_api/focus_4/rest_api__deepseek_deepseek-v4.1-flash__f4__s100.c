#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define SRV_PORT 8888
#define CAPACITY 10
#define TEXT_LEN 256

typedef struct {
    int key;
    char text[TEXT_LEN];
    int live;
} Entry;

static Entry vault[CAPACITY];

static inline void clear_vault(void) {
    int idx = 0;
    while (idx < CAPACITY) {
        vault[idx].live = 0;
        ++idx;
    }
}

static inline int locate_key(int key) {
    int idx = 0;
    while (idx < CAPACITY) {
        if (vault[idx].live && vault[idx].key == key) {
            return idx;
        }
        ++idx;
    }
    return -1;
}

static inline int insert_entry(int key, const char *text) {
    if (locate_key(key) != -1) {
        return -1;
    }
    int idx = 0;
    while (idx < CAPACITY) {
        if (!vault[idx].live) {
            vault[idx].key = key;
            strncpy(vault[idx].text, text, TEXT_LEN - 1);
            vault[idx].text[TEXT_LEN - 1] = '\0';
            vault[idx].live = 1;
            return 0;
        }
        ++idx;
    }
    return -2;
}

static inline const char *fetch_text(int key) {
    int idx = locate_key(key);
    if (idx != -1) {
        return vault[idx].text;
    }
    return NULL;
}

static inline int modify_entry(int key, const char *text) {
    int idx = locate_key(key);
    if (idx == -1) {
        return -1;
    }
    strncpy(vault[idx].text, text, TEXT_LEN - 1);
    vault[idx].text[TEXT_LEN - 1] = '\0';
    return 0;
}

static inline int remove_entry(int key) {
    int idx = locate_key(key);
    if (idx == -1) {
        return -1;
    }
    vault[idx].live = 0;
    return 0;
}

static inline void dump_entries(char *out, size_t out_len) {
    snprintf(out, out_len, "Items:\n");
    int idx = 0;
    while (idx < CAPACITY) {
        if (vault[idx].live) {
            char row[300];
            snprintf(row, sizeof(row), "ID: %d, Data: %s\n", vault[idx].key, vault[idx].text);
            strncat(out, row, out_len - strlen(out) - 1);
        }
        ++idx;
    }
}

struct req_state {
    char *body;
    size_t body_len;
};

enum http_method_kind {
    HM_GET,
    HM_POST,
    HM_PUT,
    HM_DELETE,
    HM_OTHER
};

static inline enum http_method_kind classify_method(const char *m) {
    switch (m[0]) {
        case 'G':
            return (m[1] == 'E' && m[2] == 'T' && m[3] == '\0') ? HM_GET : HM_OTHER;
        case 'P':
            switch (m[1]) {
                case 'O':
                    return (m[2] == 'S' && m[3] == 'T' && m[4] == '\0') ? HM_POST : HM_OTHER;
                case 'U':
                    return (m[2] == 'T' && m[3] == '\0') ? HM_PUT : HM_OTHER;
                default:
                    return HM_OTHER;
            }
        case 'D':
            return (m[1] == 'E' && m[2] == 'L' && m[3] == 'E' && m[4] == 'T' && m[5] == 'E' && m[6] == '\0') ? HM_DELETE : HM_OTHER;
        default:
            return HM_OTHER;
    }
}

enum url_route {
    UR_ITEMS,
    UR_ITEM,
    UR_UNKNOWN
};

static inline enum url_route classify_route(const char *u, int *id_out) {
    switch (u[0]) {
        case '/':
            switch (u[1]) {
                case 'i':
                    if (u[2] == 't' && u[3] == 'e' && u[4] == 'm' && u[5] == 's') {
                        switch (u[6]) {
                            case '\0':
                                return UR_ITEMS;
                            case '/':
                                *id_out = atoi(u + 7);
                                return UR_ITEM;
                        }
                    }
                    break;
            }
            break;
    }
    return UR_UNKNOWN;
}

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    (void)cls;
    (void)version;

    switch (*con_cls == NULL) {
        case 1: {
            struct req_state *st = malloc(sizeof(struct req_state));
            switch (st == NULL) {
                case 1:
                    return MHD_NO;
                default:
                    break;
            }
            st->body = NULL;
            st->body_len = 0;
            *con_cls = st;
            return MHD_YES;
        }
        default:
            break;
    }

    struct req_state *st = *con_cls;

    switch (*upload_data_size != 0) {
        case 1: {
            size_t new_len = st->body_len + *upload_data_size;
            char *new_body = realloc(st->body, new_len + 1);
            switch (new_body == NULL) {
                case 1:
                    free(st->body);
                    free(st);
                    *con_cls = NULL;
                    return MHD_NO;
                default:
                    break;
            }
            memcpy(new_body + st->body_len, upload_data, *upload_data_size);
            new_body[new_len] = '\0';
            st->body = new_body;
            st->body_len = new_len;
            *upload_data_size = 0;
            return MHD_YES;
        }
        default:
            break;
    }

    char reply[1024] = "";
    int http_status = MHD_HTTP_OK;
    enum http_method_kind method_kind = classify_method(method);
    int item_id = 0;
    enum url_route route = classify_route(url, &item_id);

    switch (method_kind) {
        case HM_GET:
            switch (route) {
                case UR_ITEMS:
                    dump_entries(reply, sizeof(reply));
                    break;
                case UR_ITEM: {
                    const char *found = fetch_text(item_id);
                    switch (found != NULL) {
                        case 1:
                            snprintf(reply, sizeof(reply), "ID: %d, Data: %s", item_id, found);
                            printf("Processing request for item %d\n", item_id);
                            break;
                        case 0:
                            snprintf(reply, sizeof(reply), "Item not found");
                            http_status = MHD_HTTP_NOT_FOUND;
                            printf("Item %d not found\n", item_id);
                            break;
                    }
                    break;
                }
                default:
                    snprintf(reply, sizeof(reply), "Not found");
                    http_status = MHD_HTTP_NOT_FOUND;
                    break;
            }
            break;

        case HM_POST:
            switch (route) {
                case UR_ITEMS: {
                    switch (st->body == NULL) {
                        case 1:
                            snprintf(reply, sizeof(reply), "Invalid data");
                            http_status = MHD_HTTP_BAD_REQUEST;
                            printf("Invalid data\n");
                            break;
                        case 0: {
                            char *id_pos = strstr(st->body, "id=");
                            char *data_pos = strstr(st->body, "data=");
                            switch (id_pos != NULL && data_pos != NULL) {
                                case 1: {
                                    int new_id = atoi(id_pos + 3);
                                    data_pos = data_pos + 5;
                                    int op_result = insert_entry(new_id, data_pos);
                                    switch (op_result) {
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
                                    break;
                                }
                                case 0:
                                    snprintf(reply, sizeof(reply), "Invalid data");
                                    http_status = MHD_HTTP_BAD_REQUEST;
                                    break;
                            }
                            break;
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

        case HM_PUT:
            switch (route) {
                case UR_ITEM: {
                    switch (st->body == NULL) {
                        case 1:
                            snprintf(reply, sizeof(reply), "Invalid data");
                            http_status = MHD_HTTP_BAD_REQUEST;
                            break;
                        case 0: {
                            char *data_pos = strstr(st->body, "data=");
                            switch (data_pos != NULL) {
                                case 1: {
                                    data_pos = data_pos + 5;
                                    int op_result = modify_entry(item_id, data_pos);
                                    switch (op_result) {
                                        case 0:
                                            snprintf(reply, sizeof(reply), "Item updated");
                                            break;
                                        default:
                                            snprintf(reply, sizeof(reply), "Item not found");
                                            http_status = MHD_HTTP_NOT_FOUND;
                                            break;
                                    }
                                    break;
                                }
                                case 0:
                                    snprintf(reply, sizeof(reply), "Invalid data");
                                    http_status = MHD_HTTP_BAD_REQUEST;
                                    break;
                            }
                            break;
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

        case HM_DELETE:
            switch (route) {
                case UR_ITEM: {
                    int op_result = remove_entry(item_id);
                    switch (op_result) {
                        case 0:
                            snprintf(reply, sizeof(reply), "Item deleted");
                            break;
                        default:
                            snprintf(reply, sizeof(reply), "Item not found");
                            http_status = MHD_HTTP_NOT_FOUND;
                            break;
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

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int queue_result = MHD_queue_response(connection, http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (st->body) {
        free(st->body);
    }
    free(st);
    *con_cls = NULL;
    return queue_result;
}

int main(void) {
    clear_vault();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 SRV_PORT,
                                                 NULL,
                                                 NULL,
                                                 &request_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    switch (daemon == NULL) {
        case 1:
            fprintf(stderr, "Failed to start server\n");
            return 1;
        default:
            break;
    }
    printf("Server running on port %d\n", SRV_PORT);
    getchar();
    MHD_stop_daemon(daemon);
    return 0;
}