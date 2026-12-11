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
} item_record;

item_record item_store[MAX_ITEMS];

void initialize_items(void) {
    long idx = 0;
    while (idx < MAX_ITEMS) {
        item_store[idx].active = 0;
        idx++;
    }
}

long locate_item_index(int item_id) {
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (item_store[idx].active && item_store[idx].id == item_id)
            return idx;
        idx++;
    }
    return -1;
}

int insert_item(int item_id, const char *item_data) {
    if (locate_item_index(item_id) != -1)
        return -1;
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (!item_store[idx].active) {
            item_store[idx].id = item_id;
            strncpy(item_store[idx].data, item_data, DATA_SIZE - 1);
            item_store[idx].data[DATA_SIZE - 1] = '\0';
            item_store[idx].active = 1;
            return 0;
        }
        idx++;
    }
    return -2;
}

const char* fetch_item_data(int item_id) {
    long found_index = locate_item_index(item_id);
    if (found_index != -1)
        return item_store[found_index].data;
    return NULL;
}

int modify_item(int item_id, const char *item_data) {
    long found_index = locate_item_index(item_id);
    if (found_index == -1)
        return -1;
    strncpy(item_store[found_index].data, item_data, DATA_SIZE - 1);
    item_store[found_index].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_item(int item_id) {
    long found_index = locate_item_index(item_id);
    if (found_index == -1)
        return -1;
    item_store[found_index].active = 0;
    return 0;
}

void build_items_list(char *out_buffer, size_t out_size) {
    snprintf(out_buffer, out_size, "Items:\n");
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (item_store[idx].active) {
            char entry_line[300];
            snprintf(entry_line, sizeof(entry_line), "ID: %d, Data: %s\n", item_store[idx].id, item_store[idx].data);
            strncat(out_buffer, entry_line, out_size - strlen(out_buffer) - 1);
        }
        idx++;
    }
}

struct connection_state {
    char *data;
    size_t size;
};

static enum MHD_Result handle_http_request(void *handler_context, struct MHD_Connection *mhd_connection,
                                           const char *request_url, const char *http_method,
                                           const char *http_version, const char *incoming_data,
                                           size_t *incoming_data_size, void **connection_context) {
    if (*connection_context == NULL) {
        struct connection_state *conn_state = malloc(sizeof(struct connection_state));
        if (conn_state == NULL) {
            return MHD_NO;
        }
        conn_state->data = NULL;
        conn_state->size = 0;
        *connection_context = conn_state;
        return MHD_YES;
    }

    struct connection_state *conn_state = *connection_context;

    // Handle incoming POST/PUT data
    if (*incoming_data_size != 0) {
        size_t expanded_size = conn_state->size + *incoming_data_size;
        char *expanded_data = realloc(conn_state->data, expanded_size + 1);
        if (expanded_data == NULL) {
            free(conn_state->data);
            free(conn_state);
            *connection_context = NULL;
            return MHD_NO;
        }
        memcpy(expanded_data + conn_state->size, incoming_data, *incoming_data_size);
        expanded_data[expanded_size] = '\0';
        conn_state->data = expanded_data;
        conn_state->size = expanded_size;
        *incoming_data_size = 0;
        return MHD_YES;
    }

    char response_buffer[1024] = "";
    int http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            build_items_list(response_buffer, sizeof(response_buffer));
        } else if (strncmp(request_url, "/items/", 7) == 0) {
            int item_id = atoi(request_url + 7);
            const char *item_data = fetch_item_data(item_id);
            if (item_data) {
                snprintf(response_buffer, sizeof(response_buffer), "ID: %d, Data: %s", item_id, item_data);
                printf("Processing request for item %d\n", item_id);
            } else {
                snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", item_id);
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            if (conn_state->data == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_param = strstr(conn_state->data, "id=");
                char *data_param = strstr(conn_state->data, "data=");
                if (id_param && data_param) {
                    int item_id = atoi(id_param + 3);
                    data_param = data_param + 5;
                    int op_result = insert_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item added");
                    } else if (op_result == -1) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item already exists");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response_buffer, sizeof(response_buffer), "Store full");
                        http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "PUT") == 0) {
        if (strncmp(request_url, "/items/", 7) == 0) {
            int item_id = atoi(request_url + 7);
            if (conn_state->data == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_param = strstr(conn_state->data, "data=");
                if (data_param) {
                    data_param = data_param + 5;
                    int op_result = modify_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item updated");
                    } else {
                        snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "DELETE") == 0) {
        if (strncmp(request_url, "/items/", 7) == 0) {
            int item_id = atoi(request_url + 7);
            int op_result = remove_item(item_id);
            if (op_result == 0) {
                snprintf(response_buffer, sizeof(response_buffer), "Item deleted");
            } else {
                snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response_buffer, sizeof(response_buffer), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(response_buffer),
                                            (void*)response_buffer, MHD_RESPMEM_MUST_COPY);
    enum MHD_Result queue_result = MHD_queue_response(mhd_connection, http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (conn_state->data) {
        free(conn_state->data);
    }
    free(conn_state);
    *connection_context = NULL;
    return queue_result;
}

int main() {
    initialize_items();
    struct MHD_Daemon *mhd_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                     PORT,
                                                     NULL,
                                                     NULL,
                                                     &handle_http_request,
                                                     NULL,
                                                     MHD_OPTION_END);
    if (mhd_daemon == NULL) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }
    printf("Server running on port %d\n", PORT);
    getchar();
    MHD_stop_daemon(mhd_daemon);
    return 0;
}