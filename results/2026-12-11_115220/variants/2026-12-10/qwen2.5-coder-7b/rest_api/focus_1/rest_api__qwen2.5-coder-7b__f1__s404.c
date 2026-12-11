#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <microhttpd.h>

#define PORT 8888
#define MAX_ITEMS 10
#define DATA_SIZE 256

typedef struct {
    long itemId;
    char itemData[DATA_SIZE];
    int isActive;
} Item;

Item itemStore[MAX_ITEMS];

void initializeStore() {
    long i = 0;
    while (i < MAX_ITEMS) {
        itemStore[i].isActive = 0;
        i++;
    }
}

long findItemIndex(long itemId) {
    long i = 0;
    while (i < MAX_ITEMS) {
        if (itemStore[i].isActive && itemStore[i].itemId == itemId)
            return i;
        i++;
    }
    return -1;
}

long addItem(long itemId, const char *itemData) {
    long index = findItemIndex(itemId);
    if (index != -1)
        return -1;
    long i = 0;
    while (i < MAX_ITEMS) {
        if (!itemStore[i].isActive) {
            itemStore[i].itemId = itemId;
            strncpy(itemStore[i].itemData, itemData, DATA_SIZE - 1);
            itemStore[i].itemData[DATA_SIZE - 1] = '\0';
            itemStore[i].isActive = 1;
            return 0;
        }
        i++;
    }
    return -2;
}

const char* getItemData(long itemId) {
    long index = findItemIndex(itemId);
    if (index != -1)
        return itemStore[index].itemData;
    return NULL;
}

long updateItem(long itemId, const char *itemData) {
    long index = findItemIndex(itemId);
    if (index == -1)
        return -1;
    strncpy(itemStore[index].itemData, itemData, DATA_SIZE - 1);
    itemStore[index].itemData[DATA_SIZE - 1] = '\0';
    return 0;
}

long deleteItem(long itemId) {
    long index = findItemIndex(itemId);
    if (index == -1)
        return -1;
    itemStore[index].isActive = 0;
    return 0;
}

void listItemsString(char *buffer, size_t buffer_size) {
    snprintf(buffer, buffer_size, "Items:\n");
    long i = 0;
    while (i < MAX_ITEMS) {
        if (itemStore[i].isActive) {
            char line[300];
            snprintf(line, sizeof(line), "ID: %ld, Data: %s\n", itemStore[i].itemId, itemStore[i].itemData);
            strncat(buffer, line, buffer_size - strlen(buffer) - 1);
        }
        i++;
    }
}

struct connection_info_struct {
    char *data;
    size_t size;
};

static enum MHD_Result requestHandler(void *cls, struct MHD_Connection *connection,
                                       const char *url, const char *method,
                                       const char *version, const char *upload_data,
                                       size_t *upload_data_size, void **con_cls) {
    if (*con_cls == NULL) {
        struct connection_info_struct *conInfo = malloc(sizeof(struct connection_info_struct));
        if (conInfo == NULL) {
            return MHD_NO;
        }
        conInfo->data = NULL;
        conInfo->size = 0;
        *con_cls = conInfo;
        return MHD_YES;
    }

    struct connection_info_struct *conInfo = *con_cls;

    // Handle incoming POST/PUT data
    if (*upload_data_size != 0) {
        size_t newSize = conInfo->size + *upload_data_size;
        char *newData = realloc(conInfo->data, newSize + 1);
        if (newData == NULL) {
            free(conInfo->data);
            free(conInfo);
            *con_cls = NULL;
            return MHD_NO;
        }
        memcpy(newData + conInfo->size, upload_data, *upload_data_size);
        newData[newSize] = '\0';
        conInfo->data = newData;
        conInfo->size = newSize;
        *upload_data_size = 0;
        return MHD_YES;
    }

    char response[1024] = "";
    long statusCode = MHD_HTTP_OK;

    if (strcmp(method, "GET") == 0) {
        if (strcmp(url, "/items") == 0) {
            listItemsString(response, sizeof(response));
        } else if (strncmp(url, "/items/", 7) == 0) {
            long id = atoi(url + 7);
            const char *data = getItemData(id);
            if (data) {
                snprintf(response, sizeof(response), "ID: %d, Data: %s", id, data);
                printf("Processing request for item %d\n", id);
            } else {
                snprintf(response, sizeof(response), "Item not found");
                statusCode = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", id);
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            statusCode = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "POST") == 0) {
        if (strcmp(url, "/items") == 0) {
            if (conInfo->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                statusCode = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *idStr = strstr(conInfo->data, "id=");
                char *dataStr = strstr(conInfo->data, "data=");
                if (idStr && dataStr) {
                    long id = atoi(idStr + 3);
                    dataStr = dataStr + 5;
                    long ret = addItem(id, dataStr);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item added");
                    } else if (ret == -1) {
                        snprintf(response, sizeof(response), "Item already exists");
                        statusCode = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(response, sizeof(response), "Store full");
                        statusCode = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    statusCode = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            statusCode = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "PUT") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            long id = atoi(url + 7);
            if (conInfo->data == NULL) {
                snprintf(response, sizeof(response), "Invalid data");
                statusCode = MHD_HTTP_BAD_REQUEST;
            } else {
                char *dataStr = strstr(conInfo->data, "data=");
                if (dataStr) {
                    dataStr = dataStr + 5;
                    long ret = updateItem(id, dataStr);
                    if (ret == 0) {
                        snprintf(response, sizeof(response), "Item updated");
                    } else {
                        snprintf(response, sizeof(response), "Item not found");
                        statusCode = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(response, sizeof(response), "Invalid data");
                    statusCode = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            statusCode = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(method, "DELETE") == 0) {
        if (strncmp(url, "/items/", 7) == 0) {
            long id = atoi(url + 7);
            long ret = deleteItem(id);
            if (ret == 0) {
                snprintf(response, sizeof(response), "Item deleted");
            } else {
                snprintf(response, sizeof(response), "Item not found");
                statusCode = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(response, sizeof(response), "Not found");
            statusCode = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(response, sizeof(response), "Method not allowed");
        statusCode = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhdResponse = MHD_create_response_from_buffer(strlen(response),
                                            (void*)response, MHD_RESPMEM_MUST_COPY);
    long retVal = MHD_queue_response(connection, statusCode, mhdResponse);
    MHD_destroy_response(mhdResponse);

    if (conInfo->data) {
        free(conInfo->data);
    }
    free(conInfo);
    *con_cls = NULL;
    return retVal;
}

int main() {
    initializeStore();
    struct MHD_Daemon *daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &requestHandler,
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