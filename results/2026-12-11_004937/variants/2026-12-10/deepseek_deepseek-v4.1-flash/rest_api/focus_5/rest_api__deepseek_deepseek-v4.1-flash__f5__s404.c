#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int id;
    char data[DATA_SIZE];
    int active;
} Item;

Item records[MAX_ITEMS];

void init_records(void) {
    Item *cursor = records;
    Item *end = records + MAX_ITEMS;
    while (cursor < end) {
        cursor->active = 0;
        ++cursor;
    }
}

int locate_record(int key) {
    Item *cursor = records;
    Item *end = records + MAX_ITEMS;
    while (cursor < end) {
        if (cursor->active && cursor->id == key) {
            return (int)(cursor - records);
        }
        ++cursor;
    }
    return -1;
}

int insert_record(int key, const char *payload) {
    if (locate_record(key) != -1) {
        return -1;
    }
    Item *cursor = records;
    Item *end = records + MAX_ITEMS;
    while (cursor < end) {
        if (!cursor->active) {
            cursor->id = key;
            strncpy(cursor->data, payload, DATA_SIZE - 1);
            *(cursor->data + DATA_SIZE - 1) = '\0';
            cursor->active = 1;
            return 0;
        }
        ++cursor;
    }
    return -2;
}

const char* fetch_record_data(int key) {
    int pos = locate_record(key);
    if (pos != -1) {
        return (records + pos)->data;
    }
    return NULL;
}

int modify_record(int key, const char *payload) {
    int pos = locate_record(key);
    if (pos == -1) {
        return -1;
    }
    Item *target = records + pos;
    strncpy(target->data, payload, DATA_SIZE - 1);
    *(target->data + DATA_SIZE - 1) = '\0';
    return 0;
}

int remove_record(int key) {
    int pos = locate_record(key);
    if (pos == -1) {
        return -1;
    }
    (records + pos)->active = 0;
    return 0;
}

void format_items(char *out, size_t out_size) {
    snprintf(out, out_size, "Items:\n");
    Item *cursor = records;
    Item *end = records + MAX_ITEMS;
    while (cursor < end) {
        if (cursor->active) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Data: %s\n", cursor->id, cursor->data);
            strncat(out, line, out_size - strlen(out) - 1);
        }
        ++cursor;
    }
}

struct conn_state {
    char *body;
    size_t length;
};

static enum MHD_Result serve_request(void *cls, struct MHD_Connection *connection,
                                     const char *url, const char *method,
                                     const char *version, const char *upload_data,
                                     size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct conn_state *state = calloc(1, sizeof(struct conn_state));
        if (state == NULL) {
            return MHD_NO;
        }
        *con_cls = state;
        return MHD_YES;
    }

    struct conn_state *state = *con_cls;

    if (*upload_data_size != 0) {
        size_t new_size = state->length + *upload_data_size;
        char *new_data = realloc(state->body, new_size + 1);
        if (new_data == NULL) {
            free(state->body);
            free(state);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_data + state->length, upload_data, *upload_data_size);
        *(new_data + new_size) = '\0';
        state->body = new_data;
        state->length = new_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char reply[1024] = "";
    int http_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            format_items(reply, sizeof(reply));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int item_id = atoi(url + 7);
            const char *item_data = fetch_record_data(item_id);
            if (item_data) {
                snprintf(reply, sizeof(reply), "ID: %d, Data: %s", item_id, item_data);
                printf("Processing request for item %d\n", item_id);
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                http_code = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", item_id);
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (state->body == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                http_code = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_field = strstr(state->body, "id=");
                char *data_field = strstr(state->body, "data=");
                if (id_field && data_field) {
                    int item_id = atoi(id_field + 3);
                    data_field = data_field + 5;
                    int result = insert_record(item_id, data_field);
                    if (result == 0) {
                        snprintf(reply, sizeof(reply), "Item added");
                    } else if (result == -1) {
                        snprintf(reply, sizeof(reply), "Item already exists");
                        http_code = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(reply, sizeof(reply), "Store full");
                        http_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    http_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int item_id = atoi(url + 7);
            if (state->body == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                http_code = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_field = strstr(state->body, "data=");
                if (data_field) {
                    data_field = data_field + 5;
                    int result = modify_record(item_id, data_field);
                    if (result == 0) {
                        snprintf(reply, sizeof(reply), "Item updated");
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        http_code = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    http_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int item_id = atoi(url + 7);
            int result = remove_record(item_id);
            if (result == 0) {
                snprintf(reply, sizeof(reply), "Item deleted");
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                http_code = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(reply, sizeof(reply), "Method not allowed");
        http_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, http_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (state->body) {
        free(state->body);
    }
    free(state);
    *con_cls = NULL;
    return ret_val;
}

int main(void) {
    init_records();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &serve_request,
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