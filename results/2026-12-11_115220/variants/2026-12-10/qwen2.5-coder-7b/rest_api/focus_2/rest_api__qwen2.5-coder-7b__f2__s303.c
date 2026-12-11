#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int identifier;
    char information[DATA_SIZE];
    int status;
} InventoryItem;

InventoryItem inventory[MAX_ITEMS];

void initialize_inventory() {
    for (int i = MAX_ITEMS - 1; i >= 0; i--) {
        inventory[i].status = 0;
    }
}

int locate_index(int identifier) {
    for (int i = MAX_ITEMS - 1; i >= 0; i--) {
        if (inventory[i].status && inventory[i].identifier == identifier)
            return i;
    }
    return -1;
}

int insert_item(int identifier, const char *information) {
    if (locate_index(identifier) != -1)
        return -1;
    for (int i = MAX_ITEMS - 1; i >= 0; i--) {
        if (!inventory[i].status) {
            inventory[i].identifier = identifier;
            strncpy(inventory[i].information, information, DATA_SIZE - 1);
            inventory[i].information[DATA_SIZE - 1] = '\0';
            inventory[i].status = 1;
            return 0;
        }
    }
    return -2;
}

const char* retrieve_item_information(int identifier) {
    int index = locate_index(identifier);
    if (index != -1)
        return inventory[index].information;
    return NULL;
}

int update_item_information(int identifier, const char *information) {
    int index = locate_index(identifier);
    if (index == -1)
        return -1;
    strncpy(inventory[index].information, information, DATA_SIZE - 1);
    inventory[index].information[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_item(int identifier) {
    int index = locate_index(identifier);
    if (index == -1)
        return -1;
    inventory[index].status = 0;
    return 0;
}

void compile_inventory_list(char *output, size_t output_size) {
    snprintf(output, output_size, "Inventory:\n");
    for (int i = MAX_ITEMS - 1; i >= 0; i--) {
        if (inventory[i].status) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Information: %s\n", inventory[i].identifier, inventory[i].information);
            strncat(output, line, output_size - strlen(output) - 1);
        }
    }
}

struct connection_info_struct {
    char *content;
    size_t content_length;
};

static enum MHD_Result handle_request(void *context, struct MHD_Connection *connection,
                                      const char *url, const char *method,
                                      const char *version, const char *upload_data,
                                      size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct connection_info_struct *conn_info = malloc(sizeof(struct connection_info_struct));
        if (conn_info == NULL) {
            return MHD_NO;
        }
        conn_info->content = NULL;
        conn_info->content_length = 0;
        *con_cls = conn_info;
        return MHD_YES;
    }

    struct connection_info_struct *conn_info = *con_cls;

    // Handle incoming POST/PUT data
    if (*upload_data_size != 0) {
        size_t new_size = conn_info->content_length + *upload_data_size;
        char *new_content = realloc(conn_info->content, new_size + 1);
        if (new_content == NULL) {
            free(conn_info->content);
            free(conn_info);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_content + conn_info->content_length, upload_data, *upload_data_size);
        new_content[new_size] = '\0';
        conn_info->content = new_content;
        conn_info->content_length = new_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int response_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/inventory") == 0) {
            compile_inventory_list(response, sizeof(response));
        } else if (strncmp(url, "/inventory/", 11) == 0) {
            int identifier = atoi(url + 11);
            const char *information = retrieve_item_information(identifier);
            if (information) {
                snprintf(response, sizeof(response), "ID: %d, Information: %s", identifier, information);
                printf("Processing request for item %d\n", identifier);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                response_code = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", identifier);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            response_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/inventory") == 0) {
            if (conn_info->content == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                response_code = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *identifier_str = strstr(conn_info->content, "id=");
                char *information_str = strstr(conn_info->content, "information=");
                if (identifier_str && information_str) {
                    int identifier = atoi(identifier_str + 3);
                    information_str = information_str + 12;
                    int ret = insert_item(identifier, information_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        response_code = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        response_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    response_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            response_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/inventory/", 11) == 0) {
            int identifier = atoi(url + 11);
            if (conn_info->content == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                response_code = MHD_HTTP_BAD_REQUEST;
            } else {
                char *information_str = strstr(conn_info->content, "information=");
                if (information_str) {
                    information_str = information_str + 12;
                    int ret = update_item_information(identifier, information_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        response_code = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    response_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            response_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/inventory/", 11) == 0) {
            int identifier = atoi(url + 11);
            int ret = remove_item(identifier);
            if (ret == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                response_code = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            response_code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        response_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int result = MHD_queue_response(connection, response_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (conn_info->content) {
        free(conn_info->content);
    }
    free(conn_info);
    *con_cls = NULL;
    return result;
}

int main() {
    initialize_inventory();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_request,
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