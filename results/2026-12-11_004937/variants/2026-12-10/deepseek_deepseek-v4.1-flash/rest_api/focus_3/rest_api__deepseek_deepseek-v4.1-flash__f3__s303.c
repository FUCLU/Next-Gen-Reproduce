#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define SRV_PORT 8888
#define MAX_RECORDS 10
#define DATA_LEN 256

typedef struct {
    int id;
    char data[DATA_LEN];
    int active;
} Record;

Record inventory[MAX_RECORDS];

void init_inventory_rec(int idx) {
    if (idx >= MAX_RECORDS) return;
    inventory[idx].active = 0;
    init_inventory_rec(idx + 1);
}

void init_inventory(void) {
    init_inventory_rec(0);
}

int locate_record_rec(int id, int idx) {
    if (idx >= MAX_RECORDS) return -1;
    if (inventory[idx].active && inventory[idx].id == id) return idx;
    return locate_record_rec(id, idx + 1);
}

int locate_record(int id) {
    return locate_record_rec(id, 0);
}

int insert_record_rec(int id, const char *data, int idx) {
    if (idx >= MAX_RECORDS) return -2;
    if (!inventory[idx].active) {
        inventory[idx].id = id;
        strncpy(inventory[idx].data, data, DATA_LEN - 1);
        inventory[idx].data[DATA_LEN - 1] = '\0';
        inventory[idx].active = 1;
        return 0;
    }
    return insert_record_rec(id, data, idx + 1);
}

int insert_record(int id, const char *data) {
    if (locate_record(id) != -1) return -1;
    return insert_record_rec(id, data, 0);
}

const char* fetch_record_data(int id) {
    int idx = locate_record(id);
    if (idx != -1) return inventory[idx].data;
    return NULL;
}

int modify_record(int id, const char *data) {
    int idx = locate_record(id);
    if (idx == -1) return -1;
    strncpy(inventory[idx].data, data, DATA_LEN - 1);
    inventory[idx].data[DATA_LEN - 1] = '\0';
    return 0;
}

int remove_record(int id) {
    int idx = locate_record(id);
    if (idx == -1) return -1;
    inventory[idx].active = 0;
    return 0;
}

void format_inventory_rec(char *buffer, size_t buffer_size, int idx) {
    if (idx >= MAX_RECORDS) return;
    if (inventory[idx].active) {
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", inventory[idx].id, inventory[idx].data);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
    }
    format_inventory_rec(buffer, buffer_size, idx + 1);
}

void format_inventory(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    format_inventory_rec(buffer, buffer_size, 0);
}

struct conn_state {
    char *data;
    size_t size;
};

static void handle_get(const char *path, char *resp, size_t resp_len, int *code) {
    if (strcmp(path, "/items") == 0) {
        format_inventory(resp, resp_len);
    } else if (strncmp(path, "/items/", 7) == 0) {
        int item_id = atoi(path + 7);
        const char *payload = fetch_record_data(item_id);
        if (payload) {
            snprintf(resp, resp_len, "ID: %d, Data: %s", item_id, payload);
            printf("Processing request for item %d\n", item_id);
        } else {
            snprintf(resp, resp_len, "Item not found");
            *code = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", item_id);
        }
    } else {
        snprintf(resp, resp_len, "Not found");
        *code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_post(const char *path, struct conn_state *st, char *resp, size_t resp_len, int *code) {
    if (strcmp(path, "/items") == 0) {
        if (st->data == NULL) {
            snprintf(resp, resp_len, "Invalid data");
            *code = MHD_HTTP_BAD_REQUEST;
            printf("Invalid data\n");
        } else {
            char *id_str = strstr(st->data, "id=");
            char *data_str = strstr(st->data, "data=");
            if (id_str && data_str) {
                int item_id = atoi(id_str + 3);
                data_str = data_str + 5;
                int ret = insert_record(item_id, data_str);
                if (ret == 0) {
                    snprintf(resp, resp_len, "Item added");
                } else if (ret == -1) {
                    snprintf(resp, resp_len, "Item already exists");
                    *code = MHD_HTTP_BAD_REQUEST;
                } else {
                    snprintf(resp, resp_len, "Store full");
                    *code = MHD_HTTP_SERVICE_UNAVAILABLE;
                }
            } else {
                snprintf(resp, resp_len, "Invalid data");
                *code = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_len, "Not found");
        *code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_put(const char *path, struct conn_state *st, char *resp, size_t resp_len, int *code) {
    if (strncmp(path, "/items/", 7) == 0) {
        int item_id = atoi(path + 7);
        if (st->data == NULL) {
            snprintf(resp, resp_len, "Invalid data");
            *code = MHD_HTTP_BAD_REQUEST;
        } else {
            char *data_str = strstr(st->data, "data=");
            if (data_str) {
                data_str = data_str + 5;
                int ret = modify_record(item_id, data_str);
                if (ret == 0) {
                    snprintf(resp, resp_len, "Item updated");
                } else {
                    snprintf(resp, resp_len, "Item not found");
                    *code = MHD_HTTP_NOT_FOUND;
                }
            } else {
                snprintf(resp, resp_len, "Invalid data");
                *code = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(resp, resp_len, "Not found");
        *code = MHD_HTTP_NOT_FOUND;
    }
}

static void handle_delete(const char *path, char *resp, size_t resp_len, int *code) {
    if (strncmp(path, "/items/", 7) == 0) {
        int item_id = atoi(path + 7);
        int ret = remove_record(item_id);
        if (ret == 0) {
            snprintf(resp, resp_len, "Item deleted");
        } else {
            snprintf(resp, resp_len, "Item not found");
            *code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp, resp_len, "Not found");
        *code = MHD_HTTP_NOT_FOUND;
    }
}

static enum MHD_Result http_handler(void *ctx, struct MHD_Connection *conn,
                                    const char *path, const char *verb,
                                    const char *ver, const char *chunk,
                                    size_t *chunk_len, void **closure) {
    if (*closure == NULL) {
        struct conn_state *st = malloc(sizeof(struct conn_state));
        if (st == NULL) {
            return MHD_NO;
        }
        st->data = NULL;
        st->size = 0;
        *closure = st;
        return MHD_YES;
    }

    struct conn_state *st = *closure;

    if (*chunk_len != 0) {
        size_t new_size = st->size + *chunk_len;
        char *new_data = realloc(st->data, new_size + 1);
        if (new_data == NULL) {
            free(st->data);
            free(st);
            *closure = NULL;
            return MHD_NO;
        }
        memcpy(new_data + st->size, chunk, *chunk_len);
        new_data[new_size] = '\0';
        st->data = new_data;
        st->size = new_size;
        *chunk_len = 0;
        return MHD_YES;
    }

    char resp[1024] = "";
    int code = MHD_HTTP_OK;

    if (strcmp(verb, "GET") == 0) {
        handle_get(path, resp, sizeof(resp), &code);
    } else if (strcmp(verb, "POST") == 0) {
        handle_post(path, st, resp, sizeof(resp), &code);
    } else if (strcmp(verb, "PUT") == 0) {
        handle_put(path, st, resp, sizeof(resp), &code);
    } else if (strcmp(verb, "DELETE") == 0) {
        handle_delete(path, resp, sizeof(resp), &code);
    } else {
        snprintf(resp, sizeof(resp), "Method not allowed");
        code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(resp),
                                            (void*)resp, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(conn, code, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (st->data) {
        free(st->data);
    }
    free(st);
    *closure = NULL;
    return ret_val;
}

int main() {
    init_inventory();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 SRV_PORT,
                                                 NULL,
                                                 NULL,
                                                 &http_handler,
                                                 NULL,
                                                 MHD_OPTION_END);
    if (daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", SRV_PORT);
    getchar();
    MHD_stop_daemon(daemon);
    return 0;
}