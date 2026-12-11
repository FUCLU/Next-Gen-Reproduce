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
} Product;

Product inventory[MAX_ITEMS];

void initialize_inventory() {
    long loop_index = 0;
    while (loop_index < MAX_ITEMS) {
        inventory[loop_index].is_active = 0;
        loop_index++;
    }
}

long locate_item_index(long target_id) {
    long scan_index = 0;
    while (scan_index < MAX_ITEMS) {
        if (inventory[scan_index].is_active && inventory[scan_index].item_id == target_id)
            return scan_index;
        scan_index++;
    }
    return -1;
}

long insert_item(long new_id, const char *new_data) {
    if (locate_item_index(new_id) != -1)
        return -1;
    long slot_index = 0;
    while (slot_index < MAX_ITEMS) {
        if (!inventory[slot_index].is_active) {
            inventory[slot_index].item_id = new_id;
            strncpy(inventory[slot_index].item_data, new_data, DATA_SIZE - 1);
            inventory[slot_index].item_data[DATA_SIZE - 1] = '\0';
            inventory[slot_index].is_active = 1;
            return 0;
        }
        slot_index++;
    }
    return -2;
}

const char* fetch_item_data(long target_id) {
    long found_index = locate_item_index(target_id);
    if (found_index != -1)
        return inventory[found_index].item_data;
    return NULL;
}

long modify_item(long target_id, const char *new_data) {
    long found_index = locate_item_index(target_id);
    if (found_index == -1)
        return -1;
    strncpy(inventory[found_index].item_data, new_data, DATA_SIZE - 1);
    inventory[found_index].item_data[DATA_SIZE - 1] = '\0';
    return 0;
}

long remove_item(long target_id) {
    long found_index = locate_item_index(target_id);
    if (found_index == -1)
        return -1;
    inventory[found_index].is_active = 0;
    return 0;
}

void build_items_list(char *output_buffer, size_t output_size) {
    snprintf(output_buffer, output_size, "Items:\n");
    long scan_index = 0;
    while (scan_index < MAX_ITEMS) {
        if (inventory[scan_index].is_active) {
            char item_line[300];
            snprintf(item_line, sizeof(item_line), "ID: %ld, Data: %s\n", inventory[scan_index].item_id, inventory[scan_index].item_data);
            strncat(output_buffer, item_line, output_size - strlen(output_buffer) - 1);
        }
        scan_index++;
    }
}

struct connection_details {
    char *payload;
    size_t payload_size;
};

static enum MHD_Result handle_request(void *unused_context, struct MHD_Connection *connection_handle,
                                       const char *request_url, const char *http_method,
                                       const char *http_version, const char *incoming_data,
                                       size_t *incoming_size, void **connection_context) {
    if (*connection_context == NULL) {
        struct connection_details *details_ptr = malloc(sizeof(struct connection_details));
        if (details_ptr == NULL) {
            return MHD_NO;
        }
        details_ptr->payload = NULL;
        details_ptr->payload_size = 0;
        *connection_context = details_ptr;
        return MHD_YES;
    }

    struct connection_details *details_ptr = *connection_context;

    // Handle incoming POST/PUT data
    if (*incoming_size != 0) {
        size_t combined_size = details_ptr->payload_size + *incoming_size;
        char *expanded_data = realloc(details_ptr->payload, combined_size + 1);
        if (expanded_data == NULL) {
            free(details_ptr->payload);
            free(details_ptr);
            *connection_context = NULL;
            return MHD_NO;
        }
        memcpy(expanded_data + details_ptr->payload_size, incoming_data, *incoming_size);
        expanded_data[combined_size] = '\0';
        details_ptr->payload = expanded_data;
        details_ptr->payload_size = combined_size;
        *incoming_size = 0;
        return MHD_YES;
    }

    char response_buffer[1024] = "";
    long response_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            build_items_list(response_buffer, sizeof(response_buffer));
        } else if (strncmp(request_url, "/items/", 7) == 0) {
            long item_id = atoi(request_url + 7);
            const char *item_data = fetch_item_data(item_id);
            if (item_data) {
                snprintf(response_buffer, sizeof(response_buffer), "ID: %ld, Data: %s", item_id, item_data);
                printf("Processing request for item %ld\n", item_id);
            } else {
                snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                response_status = MHD_HTTP_NOT_FOUND;
                printf("Item %ld not found\n", item_id);
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            response_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(request_url, "/items") == 0) {
            if (details_ptr->payload == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                response_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_parameter = strstr(details_ptr->payload, "id=");
                char *data_parameter = strstr(details_ptr->payload, "data=");
                if (id_parameter && data_parameter) {
                    long item_id = atoi(id_parameter + 3);
                    data_parameter = data_parameter + 5;
                    long operation_result = insert_item(item_id, data_parameter);
                    if (operation_result == 0) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item added");
                    } else if (operation_result == -1) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item already exists");
                        response_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response_buffer, sizeof(response_buffer), "Store full");
                        response_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                    response_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            response_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "PUT") == 0) {
        if (strncmp(request_url, "/items/", 7) == 0) {
            long item_id = atoi(request_url + 7);
            if (details_ptr->payload == NULL) {
                snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                response_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_parameter = strstr(details_ptr->payload, "data=");
                if (data_parameter) {
                    data_parameter = data_parameter + 5;
                    long operation_result = modify_item(item_id, data_parameter);
                    if (operation_result == 0) {
                        snprintf(response_buffer, sizeof(response_buffer), "Item updated");
                    } else {
                        snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                        response_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response_buffer, sizeof(response_buffer), "Invalid data");
                    response_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            response_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "DELETE") == 0) {
        if (strncmp(request_url, "/items/", 7) == 0) {
            long item_id = atoi(request_url + 7);
            long operation_result = remove_item(item_id);
            if (operation_result == 0) {
                snprintf(response_buffer, sizeof(response_buffer), "Item deleted");
            } else {
                snprintf(response_buffer, sizeof(response_buffer), "Item not found");
                response_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response_buffer, sizeof(response_buffer), "Not found");
            response_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response_buffer, sizeof(response_buffer), "Method not allowed");
        response_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response_ptr = MHD_create_response_from_buffer(strlen(response_buffer),
                                            (void*)response_buffer, MHD_RESPMEM_MUST_COPY);
    long queue_result = MHD_queue_response(connection_handle, response_status, mhd_response_ptr);
    MHD_destroy_response(mhd_response_ptr);

    if (details_ptr->payload) {
        free(details_ptr->payload);
    }
    free(details_ptr);
    *connection_context = NULL;
    return queue_result;
}

int main() {
    initialize_inventory();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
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