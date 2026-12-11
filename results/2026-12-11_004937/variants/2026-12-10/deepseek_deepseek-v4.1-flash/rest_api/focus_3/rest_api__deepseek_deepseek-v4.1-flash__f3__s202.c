#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define SRV_PORT 8888
#define MAX_RECORDS 10
#define PAYLOAD_SIZE 256

typedef struct {
    int item_id;
    char payload[PAYLOAD_SIZE];
    int is_active;
} Record;

Record inventory[MAX_RECORDS];

void init_inventory_rec(int pos) {
    if (pos >= MAX_RECORDS) return;
    inventory[pos].is_active = 0;
    init_inventory_rec(pos + 1);
}

void init_inventory(void) {
    init_inventory_rec(0);
}

int find_record_rec(int pos, int target_id) {
    if (pos >= MAX_RECORDS) return -1;
    if (inventory[pos].is_active && inventory[pos].item_id == target_id)
        return pos;
    return find_record_rec(pos + 1, target_id);
}

int find_record(int target_id) {
    return find_record_rec(0, target_id);
}

int find_free_slot_rec(int pos) {
    if (pos >= MAX_RECORDS) return -1;
    if (!inventory[pos].is_active) return pos;
    return find_free_slot_rec(pos + 1);
}

int insert_record(int id, const char *data) {
    if (find_record(id) != -1)
        return -1;
    int slot = find_free_slot_rec(0);
    if (slot == -1)
        return -2;
    inventory[slot].item_id = id;
    strncpy(inventory[slot].payload, data, PAYLOAD_SIZE - 1);
    inventory[slot].payload[PAYLOAD_SIZE - 1] = '\0';
    inventory[slot].is_active = 1;
    return 0;
}

const char* fetch_record_data(int id) {
    int idx = find_record(id);
    if (idx != -1)
        return inventory[idx].payload;
    return NULL;
}

int modify_record(int id, const char *data) {
    int idx = find_record(id);
    if (idx == -1)
        return -1;
    strncpy(inventory[idx].payload, data, PAYLOAD_SIZE - 1);
    inventory[idx].payload[PAYLOAD_SIZE - 1] = '\0';
    return 0;
}

int remove_record(int id) {
    int idx = find_record(id);
    if (idx == -1)
        return -1;
    inventory[idx].is_active = 0;
    return 0;
}

void append_items_rec(char *buffer, size_t buffer_size, int pos) {
    if (pos >= MAX_RECORDS) return;
    if (inventory[pos].is_active) {
        char line[300];
        snprintf(line, sizeof(line), "ID: %d, Data: %s\n", inventory[pos].item_id, inventory[pos].payload);
        strncat(buffer, line, buffer_size - strlen(buffer) - 1);
    }
    append_items_rec(buffer, buffer_size, pos + 1);
}

void format_inventory(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    append_items_rec(buffer, buffer_size, 0);
}

struct connection_state {
    char *body;
    size_t body_len;
};

static int handle_get(const char *path, char *response, size_t response_size) {
    int status = MHD_HTTP_OK;
    if (strcmp(path, "/items") == 0) {
        format_inventory(response, response_size);
    } else if (strncmp(path, "/items/", 7) == 0) {
        int id = atoi(path + 7);
        const char *data = fetch_record_data(id);
        if (data) {
            snprintf(response, response_size, "ID: %d, Data: %s", id, data);
            printf("Processing request for item %d\n", id);
        } else {
            snprintf(response, response_size, "Item not found");
            status = MHD_HTTP_NOT_FOUND;
            printf("Item %d not found\n", id);
        }
    } else {
        snprintf(response, response_size, "Not found");
        status = MHD_HTTP_NOT_FOUND;
    }
    return status;
}

static int handle_post(const char *path, struct connection_state *state, char *response, size_t response_size) {
    int status = MHD_HTTP_OK;
    if (strcmp(path, "/items") == 0) {
        if (state->body == NULL) {
            snprintf(response, response_size, "Invalid data");
            status = MHD_HTTP_BAD_REQUEST;
            printf("Invalid data\n");
        } else {
            char *id_str = strstr(state->body, "id=");
            char *data_str = strstr(state->body, "data=");
            if (id_str && data_str) {
                int id = atoi(id_str + 3);
                data_str = data_str + 5;
                int ret = insert_record(id, data_str);
                if (ret == 0) {
                    snprintf(response, response_size, "Item added");
                } else if (ret == -1) {
                    snprintf(response, response_size, "Item already exists");
                    status = MHD_HTTP_BAD_REQUEST;
                } else {
                    snprintf(response, response_size, "Store full");
                    status = MHD_HTTP_SERVICE_UNAVAILABLE;
                }
            } else {
                snprintf(response, response_size, "Invalid data");
                status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(response, response_size, "Not found");
        status = MHD_HTTP_NOT_FOUND;
    }
    return status;
}

static int handle_put(const char *path, struct connection_state *state, char *response, size_t response_size) {
    int status = MHD_HTTP_OK;
    if (strncmp(path, "/items/", 7) == 0) {
        int id = atoi(path + 7);
        if (state->body == NULL) {
            snprintf(response, response_size, "Invalid data");
            status = MHD_HTTP_BAD_REQUEST;
        } else {
            char *data_str = strstr(state->body, "data=");
            if (data_str) {
                data_str = data_str + 5;
                int ret = modify_record(id, data_str);
                if (ret == 0) {
                    snprintf(response, response_size, "Item updated");
                } else {
                    snprintf(response, response_size, "Item not found");
                    status = MHD_HTTP_NOT_FOUND;
                }
            } else {
                snprintf(response, response_size, "Invalid data");
                status = MHD_HTTP_BAD_REQUEST;
            }
        }
    } else {
        snprintf(response, response_size, "Not found");
        status = MHD_HTTP_NOT_FOUND;
    }
    return status;
}

static int handle_delete(const char *path, char *response, size_t response_size) {
    int status = MHD_HTTP_OK;
    if (strncmp(path, "/items/", 7) == 0) {
        int id = atoi(path + 7);
        int ret = remove_record(id);
        if (ret == 0) {
            snprintf(response, response_size, "Item deleted");
        } else {
            snprintf(response, response_size, "Item not found");
            status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, response_size, "Not found");
        status = MHD_HTTP_NOT_FOUND;
    }
    return status;
}

static enum MHD_Result handle_request(void *context, struct MHD_Connection *conn,
                                      const char *path, const char *http_method,
                                      const char *http_version, const char *incoming_data,
                                      size_t *incoming_size, void **conn_state_ptr) {
    if (*conn_state_ptr == NULL) {
        struct connection_state *state = malloc(sizeof(struct connection_state));
        if (state == NULL) {
            return MHD_NO;
        }
        state->body = NULL;
        state->body_len = 0;
        *conn_state_ptr = state;
        return MHD_YES;
    }

    struct connection_state *state = *conn_state_ptr;

    if (*incoming_size != 0) {
        size_t new_len = state->body_len + *incoming_size;
        char *new_body = realloc(state->body, new_len + 1);
        if (new_body == NULL) {
            free(state->body);
            free(state);
            *conn_state_ptr = NULL;
            return MHD_NO;
        }
        memcpy(new_body + state->body_len, incoming_data, *incoming_size);
        new_body[new_len] = '\0';
        state->body = new_body;
        state->body_len = new_len;
        *incoming_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        status_code = handle_get(path, response, sizeof(response));
    } else if (strcmp(http_method, "POST") == 0) {
        status_code = handle_post(path, state, response, sizeof(response));
    } else if (strcmp(http_method, "PUT") == 0) {
        status_code = handle_put(path, state, response, sizeof(response));
    } else if (strcmp(http_method, "DELETE") == 0) {
        status_code = handle_delete(path, response, sizeof(response));
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(conn, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (state->body) {
        free(state->body);
    }
    free(state);
    *conn_state_ptr = NULL;
    return ret_val;
}

int main() {
    init_inventory();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 SRV_PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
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