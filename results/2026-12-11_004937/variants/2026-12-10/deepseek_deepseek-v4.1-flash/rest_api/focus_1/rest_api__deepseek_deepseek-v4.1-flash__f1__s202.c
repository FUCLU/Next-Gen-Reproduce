#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    long item_id;
    char item_data[DATA_SIZE];
    long is_active;
} Item;

Item item_store[MAX_ITEMS];

void init_store() {
    long init_index = 0;
    while (init_index < MAX_ITEMS) {
        item_store[init_index].is_active = 0;
        init_index++;
    }
}

long find_index(long requested_id) {
    long search_index = 0;
    while (search_index < MAX_ITEMS) {
        if (item_store[search_index].is_active && item_store[search_index].item_id == requested_id)
            return search_index;
        search_index++;
    }
    return -1;
}

long add_item(long requested_id, const char *payload_data) {
    if (find_index(requested_id) != -1)
        return -1;
    long add_index = 0;
    while (add_index < MAX_ITEMS) {
        if (!item_store[add_index].is_active) {
            item_store[add_index].item_id = requested_id;
            strncpy(item_store[add_index].item_data, payload_data, DATA_SIZE - 1);
            item_store[add_index].item_data[DATA_SIZE - 1] = '\0';
            item_store[add_index].is_active = 1;
            return 0;
        }
        add_index++;
    }
    return -2;
}

const char* get_item_data(long requested_id) {
    long found_index = find_index(requested_id);
    if (found_index != -1)
        return item_store[found_index].item_data;
    return NULL;
}

long update_item(long requested_id, const char *payload_data) {
    long found_index = find_index(requested_id);
    if (found_index == -1)
        return -1;
    strncpy(item_store[found_index].item_data, payload_data, DATA_SIZE - 1);
    item_store[found_index].item_data[DATA_SIZE - 1] = '\0';
    return 0;
}

long delete_item(long requested_id) {
    long found_index = find_index(requested_id);
    if (found_index == -1)
        return -1;
    item_store[found_index].is_active = 0;
    return 0;
}

void list_items_str(char *output_buffer, size_t output_buffer_size) {
    snprintf(output_buffer, output_buffer_size, "Items:\n");
    long list_index = 0;
    while (list_index < MAX_ITEMS) {
        if (item_store[list_index].is_active) {
            char item_line[300];
            snprintf(item_line, sizeof(item_line), "ID: %ld, Data: %s\n", item_store[list_index].item_id, item_store[list_index].item_data);
            strncat(output_buffer, item_line, output_buffer_size - strlen(output_buffer) - 1);
        }
        list_index++;
    }
}

struct connection_info_struct {
    char *payload;
    size_t payload_size;
};

static enum MHD_Result request_handler(void *context, struct MHD_Connection *conn,
                                       const char *request_url, const char *http_method,
                                       const char *http_version, const char *incoming_data,
                                       size_t *incoming_data_size, void **connection_context) {
    if (*connection_context == NULL) {
        struct connection_info_struct *conn_info = malloc(sizeof(struct connection_info_struct));
        if (conn_info == NULL) {
            return MHD_NO;
        }
        conn_info->payload = NULL;
        conn_info->payload_size = 0;
        *connection_context = conn_info;
        return MHD_YES;
    }

    struct connection_info_struct *conn_info = *connection_context;

    if (*incoming_data_size != 0) {
        size_t combined_size = conn_info->payload_size + *incoming_data_size;
        char *expanded_data = realloc(conn_info->payload, combined_size + 1);
        if (expanded_data == NULL) {
            free(conn_info->payload);
            free(conn_info);
            *connection_context = NULL;
            return MHD_NO;
        }
        memcpy(expanded_data + conn_info->payload_size, incoming_data, *incoming_data_size);
        expanded_data[combined_size] = '\0';
        conn_info->payload = expanded_data;
        conn_info->payload_size = combined_size;
        *incoming_data_size = 0;
        return MHD_YES;
    }

    char response_buffer[1024] = "";
    long http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            list_items_str(response_buffer, sizeof(response_buffer));
        } else if (strncmp(request_url, "/items/", 7) == 0) {
            long requested_id = atoi(request_url + 7);
            const char *item_data_ptr = get_item_data(requested_id);
            if (item_data_ptr) {
                snprintf(response_buffer, sizeof(response_buffer), "ID: %ld, Data: %s", requested_id, item_data_ptr);
                printf("Processing request for item %ld\n", requested_id);
            } else {
                snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %ld not found\n", requested_id);
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            if (conn_info->payload == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_field = strstr(conn_info->payload, "id=");
                char *data_field = strstr(conn_info->payload, "data=");
                if (id_field && data_field) {
                    long requested_id = atoi(id_field + 3);
                    data_field = data_field + 5;
                    long operation_result = add_item(requested_id, data_field);
                    if (operation_result == 0) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item added");
                    } else if (operation_result == -1) {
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
            long requested_id = atoi(request_url + 7);
            if (conn_info->payload == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_field = strstr(conn_info->payload, "data=");
                if (data_field) {
                    data_field = data_field + 5;
                    long operation_result = update_item(requested_id, data_field);
                    if (operation_result == 0) {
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
            long requested_id = atoi(request_url + 7);
            long operation_result = delete_item(requested_id);
            if (operation_result == 0) {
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
    long queue_result = MHD_queue_response(conn, (unsigned int)http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (conn_info->payload) {
        free(conn_info->payload);
    }
    free(conn_info);
    *connection_context = NULL;
    return (enum MHD_Result)queue_result;
}

int main() {
    init_store();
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