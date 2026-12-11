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
    long item_active;
} Item;

Item item_store[MAX_ITEMS];

void init_store() {
    long index = 0;
    while (index < MAX_ITEMS) {
        item_store[index].item_active = 0;
        index++;
    }
}

long find_index(long target_id) {
    long index = 0;
    while (index < MAX_ITEMS) {
        if (item_store[index].item_active && item_store[index].item_id == target_id)
            return index;
        index++;
    }
    return -1;
}

long add_item(long new_id, const char *new_data) {
    if (find_index(new_id) != -1)
        return -1;
    long index = 0;
    while (index < MAX_ITEMS) {
        if (!item_store[index].item_active) {
            item_store[index].item_id = new_id;
            strncpy(item_store[index].item_data, new_data, DATA_SIZE - 1);
            item_store[index].item_data[DATA_SIZE - 1] = '\0';
            item_store[index].item_active = 1;
            return 0;
        }
        index++;
    }
    return -2;
}

const char* get_item_data(long target_id) {
    long found_index = find_index(target_id);
    if (found_index != -1)
        return item_store[found_index].item_data;
    return NULL;
}

long update_item(long target_id, const char *new_data) {
    long found_index = find_index(target_id);
    if (found_index == -1)
        return -1;
    strncpy(item_store[found_index].item_data, new_data, DATA_SIZE - 1);
    item_store[found_index].item_data[DATA_SIZE - 1] = '\0';
    return 0;
}

long delete_item(long target_id) {
    long found_index = find_index(target_id);
    if (found_index == -1)
        return -1;
    item_store[found_index].item_active = 0;
    return 0;
}

void list_items_str(char *output_buffer, size_t output_size) {
    snprintf(output_buffer, output_size, "Items:\n");
    long index = 0;
    while (index < MAX_ITEMS) {
        if (item_store[index].item_active) {
            char item_line[300];
            snprintf(item_line, sizeof(item_line), "ID: %ld, Data: %s\n", item_store[index].item_id, item_store[index].item_data);
            strncat(output_buffer, item_line, output_size - strlen(output_buffer) - 1);
        }
        index++;
    }
}

struct connection_info_struct {
    char *payload_data;
    size_t payload_size;
};

static enum MHD_Result request_handler(void *context, struct MHD_Connection *conn,
                                       const char *path, const char *http_method,
                                       const char *http_version, const char *incoming_data,
                                       size_t *incoming_size, void **connection_state) {
    if (*connection_state == NULL) {
        struct connection_info_struct *conn_info = malloc(sizeof(struct connection_info_struct));
        if (conn_info == NULL) {
            return MHD_NO;
        }
        conn_info->payload_data = NULL;
        conn_info->payload_size = 0;
        *connection_state = conn_info;
        return MHD_YES;
    }

    struct connection_info_struct *conn_info = *connection_state;

    // Handle incoming POST/PUT data
    if (*incoming_size != 0) {
        size_t expanded_size = conn_info->payload_size + *incoming_size;
        char *expanded_data = realloc(conn_info->payload_data, expanded_size + 1);
        if (expanded_data == NULL) {
            free(conn_info->payload_data);
            free(conn_info);
            *connection_state = NULL;
            return MHD_NO;
        }
        memcpy(expanded_data + conn_info->payload_size, incoming_data, *incoming_size);
        expanded_data[expanded_size] = '\0';
        conn_info->payload_data = expanded_data;
        conn_info->payload_size = expanded_size;
        *incoming_size = 0;
        return MHD_YES;
    }

    char reply_buffer[1024] = "";
    long http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(path, "/items") == 0) {
            list_items_str(reply_buffer, sizeof(reply_buffer));
        } else if (strncmp(path, "/items/", 7) == 0) {
            long item_id = atoi(path + 7);
            const char *item_data = get_item_data(item_id);
            if (item_data) {
                snprintf(reply_buffer, sizeof(reply_buffer), "ID: %ld, Data: %s", item_id, item_data);
                printf("Processing request for item %ld\n", item_id);
            } else {
                snprintf(reply_buffer, sizeof(reply_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %ld not found\n", item_id);
            }
        } else {
            snprintf(reply_buffer, sizeof(reply_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(path, "/items") == 0) {
            if (conn_info->payload_data == NULL) {
                snprintf(reply_buffer, sizeof(reply_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_param = strstr(conn_info->payload_data, "id=");
                char *data_param = strstr(conn_info->payload_data, "data=");
                if (id_param && data_param) {
                    long item_id = atoi(id_param + 3);
                    data_param = data_param + 5;
                    long op_result = add_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(reply_buffer, sizeof(reply_buffer), "Item added");
                    } else if (op_result == -1) {
                        snprintf(reply_buffer, sizeof(reply_buffer), "Item already exists");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(reply_buffer, sizeof(reply_buffer), "Store full");
                        http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(reply_buffer, sizeof(reply_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply_buffer, sizeof(reply_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "PUT") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            long item_id = atoi(path + 7);
            if (conn_info->payload_data == NULL) {
                snprintf(reply_buffer, sizeof(reply_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_param = strstr(conn_info->payload_data, "data=");
                if (data_param) {
                    data_param = data_param + 5;
                    long op_result = update_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(reply_buffer, sizeof(reply_buffer), "Item updated");
                    } else {
                        snprintf(reply_buffer, sizeof(reply_buffer), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(reply_buffer, sizeof(reply_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply_buffer, sizeof(reply_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "DELETE") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            long item_id = atoi(path + 7);
            long op_result = delete_item(item_id);
            if (op_result == 0) {
                snprintf(reply_buffer, sizeof(reply_buffer), "Item deleted");
            } else {
                snprintf(reply_buffer, sizeof(reply_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(reply_buffer, sizeof(reply_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(reply_buffer, sizeof(reply_buffer), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(reply_buffer),
                                            (void*)reply_buffer, MHD_RESPMEM_MUST_COPY);
    long queue_result = MHD_queue_response(conn, (unsigned int)http_status, mhd_response);
    MHD_destroy_response(mhd_response);

    if (conn_info->payload_data) {
        free(conn_info->payload_data);
    }
    free(conn_info);
    *connection_state = NULL;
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