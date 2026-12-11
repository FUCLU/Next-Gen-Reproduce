#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    int identifier;
    char content[DATA_SIZE];
    int status;
} Item;

Item inventory[MAX_ITEMS];

void initialize_inventory() {
    for (int i = MAX_ITEMS - 1; i >= 0; i--) {
        inventory[i].status = 0;
    }
}

int locate_index(int identifier) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i].status && inventory[i].identifier == identifier)
            return i;
    }
    return -1;
}

int insert_item(int identifier, const char *content) {
    if (locate_index(identifier) != -1)
        return -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!inventory[i].status) {
            inventory[i].identifier = identifier;
            strncpy(inventory[i].content, content, DATA_SIZE - 1);
            inventory[i].content[DATA_SIZE - 1] = '\0';
            inventory[i].status = 1;
            return 0;
        }
    }
    return -2;
}

const char* retrieve_item_content(int identifier) {
    int index = locate_index(identifier);
    if (index != -1)
        return inventory[index].content;
    return NULL;
}

int update_item_content(int identifier, const char *content) {
    int index = locate_index(identifier);
    if (index == -1)
        return -1;
    strncpy(inventory[index].content, content, DATA_SIZE - 1);
    inventory[index].content[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_item(int identifier) {
    int index = locate_index(identifier);
    if (index == -1)
        return -1;
    inventory[index].status = 0;
    return 0;
}

void compile_inventory_list(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Inventory:\n");
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (inventory[i].status) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %d, Content: %s\n", inventory[i].identifier, inventory[i].content);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
    }
}

struct connection_info_struct {
    char *data;
    size_t size;
};

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct connection_info_struct *con_info = malloc(sizeof(struct connection_info_struct));
        if (con_info == NULL) {
            return MHD_NO;
        }
        con_info->data = NULL;
        con_info->size = 0;
        *con_cls = con_info;
        return MHD_YES;
    }

    struct connection_info_struct *con_info = *con_cls;

    // Handle incoming POST/PUT data
    if (*upload_data_size != 0) {
        size_t new_size = con_info->size + *upload_data_size;
        char *new_data = realloc(con_info->data, new_size + 1);
        if (new_data == NULL) {
            free(con_info->data);
            free(con_info);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(new_data + con_info->size, upload_data, *upload_data_size);
        new_data[new_size] = '\0';
        con_info->data = new_data;
        con_info->size = new_size;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    int status_code = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            compile_inventory_list(response, sizeof(response));
        } else if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            const char *content = retrieve_item_content(id);
            if (content) {
                snprintf(response, sizeof(response), "ID: %d, Content: %s", id, content);
                printf("Processing request for item %d\n", id);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (con_info->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_str = strstr(con_info->data, "id=");
                char *content_str = strstr(con_info->data, "content=");
                if (id_str && content_str) {
                    int id = atoi(id_str + 3);
                    content_str = content_str + 8;
                    int ret = insert_item(id, content_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        status_code = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        status_code = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            if (con_info->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                status_code = MHD_HTTP_BAD_REQUEST;
            } else {
                char *content_str = strstr(con_info->data, "content=");
                if (content_str) {
                    content_str = content_str + 8;
                    int ret = update_item_content(id, content_str);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        status_code = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    status_code = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            int id = atoi(url + 7);
            int ret = remove_item(id);
            if (ret == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                status_code = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            status_code = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        status_code = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_response = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    int ret_val = MHD_queue_response(connection, status_code, mhd_response);
    MHD_destroy_response(mhd_response);

    if (con_info->data) {
        free(con_info->data);
    }
    free(con_info);
    *con_cls = NULL;
    return ret_val;
}

int main() {
    initialize_inventory();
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