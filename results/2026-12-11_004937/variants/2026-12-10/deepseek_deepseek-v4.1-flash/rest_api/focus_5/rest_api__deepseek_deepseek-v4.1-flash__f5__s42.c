#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_RECORDS 10
#define PAYLOAD_SIZE 256

typedef struct {
    int id;
    char data[PAYLOAD_SIZE];
    int active;
} Record;

Record *inventory = NULL;

void initialize_inventory() {
    inventory = calloc(MAX_RECORDS, sizeof(Record));
    if (inventory == NULL) {
        exit(1);
    }
    Record *ptr = inventory;
    Record *end = inventory + MAX_RECORDS;
    while (ptr < end) {
        ptr->active = 0;
        ptr++;
    }
}

Record *locate_record(int record_id) {
    Record *ptr = inventory;
    Record *end = inventory + MAX_RECORDS;
    while (ptr < end) {
        if (ptr->active && ptr->id == record_id)
            return ptr;
        ptr++;
    }
    return NULL;
}

int insert_record(int record_id, const char *payload) {
    if (locate_record(record_id) != NULL)
        return -1;
    Record *ptr = inventory;
    Record *end = inventory + MAX_RECORDS;
    while (ptr < end) {
        if (!ptr->active) {
            ptr->id = record_id;
            strncpy(ptr->data, payload, PAYLOAD_SIZE - 1);
            *(ptr->data + PAYLOAD_SIZE - 1) = '\0';
            ptr->active = 1;
            return 0;
        }
        ptr++;
    }
    return -2;
}

const char* fetch_record_payload(int record_id) {
    Record *found = locate_record(record_id);
    if (found != NULL)
        return found->data;
    return NULL;
}

int modify_record(int record_id, const char *payload) {
    Record *found = locate_record(record_id);
    if (found == NULL)
        return -1;
    strncpy(found->data, payload, PAYLOAD_SIZE - 1);
    *(found->data + PAYLOAD_SIZE - 1) = '\0';
    return 0;
}

int remove_record(int record_id) {
    Record *found = locate_record(record_id);
    if (found == NULL)
        return -1;
    found->active = 0;
    return 0;
}

void render_inventory(char *out_buf, size_t out_size) {
    snprintf(out_buf, out_size, "Items:\n");
    Record *ptr = inventory;
    Record *end = inventory + MAX_RECORDS;
    while (ptr < end) {
        if (ptr->active) {
            char entry_line[300];
            snprintf(entry_line, sizeof(entry_line), "ID: %d, Data: %s\n", ptr->id, ptr->data);
            strncat(out_buf, entry_line, out_size - strlen(out_buf) - 1);
        }
        ptr++;
    }
}

struct request_context {
    char *data;
    size_t size;
};

static enum MHD_Result handle_request(void *user_data, struct MHD_Connection *connection,
                                      const char *path, const char *http_method,
                                      const char *http_version, const char *chunk_data,
                                      size_t *chunk_size, void **context_ptr) {
    if (*context_ptr == NULL) {
        struct request_context *ctx = malloc(sizeof(struct request_context));
        if (ctx == NULL) {
            return MHD_NO;
        }
        ctx->data = NULL;
        ctx->size = 0;
        *context_ptr = ctx;
        return MHD_YES;
    }

    struct request_context *ctx = *context_ptr;

    if (*chunk_size != 0) {
        size_t combined_size = ctx->size + *chunk_size;
        char *expanded_data = realloc(ctx->data, combined_size + 1);
        if (expanded_data == NULL) {
            free(ctx->data);
            free(ctx);
            *context_ptr = NULL;
            return MHD_NO;
        }
        memcpy(expanded_data + ctx->size, chunk_data, *chunk_size);
        *(expanded_data + combined_size) = '\0';
        ctx->data = expanded_data;
        ctx->size = combined_size;
        *chunk_size = 0;
        return MHD_YES;
    }

    char reply[1024] = "";
    int http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(path, "/items") == 0) {
            render_inventory(reply, sizeof(reply));
        } else if (strncmp(path, "/items/", 7) == 0) {
            int record_id = atoi(path + 7);
            const char *payload = fetch_record_payload(record_id);
            if (payload) {
                snprintf(reply, sizeof(reply), "ID: %d, Data: %s", record_id, payload);
                printf("Processing request for item %d\n", record_id);
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", record_id);
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(path, "/items") == 0) {
            if (ctx->data == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_param = strstr(ctx->data, "id=");
                char *payload_param = strstr(ctx->data, "data=");
                if (id_param && payload_param) {
                    int record_id = atoi(id_param + 3);
                    payload_param = payload_param + 5;
                    int result = insert_record(record_id, payload_param);
                    if (result == 0) {
                        snprintf(reply, sizeof(reply), "Item added");
                    } else if (result == -1) {
                        snprintf(reply, sizeof(reply), "Item already exists");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(reply, sizeof(reply), "Store full");
                        http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "PUT") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            int record_id = atoi(path + 7);
            if (ctx->data == NULL) {
                snprintf(reply, sizeof(reply), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *payload_param = strstr(ctx->data, "data=");
                if (payload_param) {
                    payload_param = payload_param + 5;
                    int result = modify_record(record_id, payload_param);
                    if (result == 0) {
                        snprintf(reply, sizeof(reply), "Item updated");
                    } else {
                        snprintf(reply, sizeof(reply), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(reply, sizeof(reply), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "DELETE") == 0) {
        if (strncmp(path, "/items/", 7) == 0) {
            int record_id = atoi(path + 7);
            int result = remove_record(record_id);
            if (result == 0) {
                snprintf(reply, sizeof(reply), "Item deleted");
            } else {
                snprintf(reply, sizeof(reply), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(reply, sizeof(reply), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(reply, sizeof(reply), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(reply),
                                            (void*)reply, MHD_RESPMEM_MUST_COPY);
    int queue_result = MHD_queue_response(connection, http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *context_ptr = NULL;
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
    free(inventory);
    return 0;
}