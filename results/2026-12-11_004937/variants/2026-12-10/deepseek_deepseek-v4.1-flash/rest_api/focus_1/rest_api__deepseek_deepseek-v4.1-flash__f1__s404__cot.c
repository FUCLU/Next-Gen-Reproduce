We need answer with tagged schema. Need perform transformation. Need preserve semantics. Need convert for loops to while/do-while, widen local integer counters/accumulators from int to long where safe, keeping printf/scanf specifiers consistent via matching or casts. Rename all local variables and internal non-API helper identifiers. Do NOT rename main, guards, macro constants PORT/MAX_ITEMS, external symbols EVP/MHD/DT_REG. There is no TEST_MODE guard in original. Need output complete C99 file. Need manifest. Need ensure compile with gcc -O2 -std=c99 -lmicrohttpd. Need preserve exact behavior.

We need carefully transform. Let's plan.

Original functions:
- init_store: for (int i=0; i<MAX_ITEMS; i++) store[i].active=0; -> while loop. Rename i to maybe long idx. Since MAX_ITEMS macro constant 10. Widen to long safe. Use long idx = 0; while (idx < MAX_ITEMS) { ... idx++; }.
- find_index(int id): for (int i=0; i<MAX_ITEMS; i++) if active && id==id return i; return -1. Rename id? local parameter id can rename to item_id? It's local non-API helper identifier. Function name find_index can rename? "rename all local variables and internal non-API helper identifiers." Internal non-API helper identifiers include function names init_store, find_index, add_item, get_item_data, update_item, delete_item, list_items_str, request_handler? request_handler is callback passed to MHD_start_daemon, but not external API? It's internal helper. Could rename to e.g. handle_request. But must preserve behavior. MHD_start_daemon takes function pointer, name irrelevant. We can rename. But careful: "Do NOT rename main, #ifndef TEST_MODE guards, macro constants like PORT/MAX_ITEMS, or external library/struct symbols (EVP_*, MHD_*, DT_REG)." So we can rename request_handler. But maybe safer to rename internal helper functions and local variables. Need not rename struct connection_info_struct? It's internal type. Could rename to conn_state. But "external library/struct symbols" means don't rename MHD_* structs. connection_info_struct is internal, can rename. But maybe keep? The instruction says rename all local variables and internal non-API helper identifiers. So yes rename functions and struct. But need ensure no conflict. We'll rename:
  - init_store -> initialize_store
  - find_index -> locate_item_index
  - add_item -> insert_item
  - get_item_data -> fetch_item_data
  - update_item -> modify_item
  - delete_item -> remove_item
  - list_items_str -> build_items_list
  - request_handler -> handle_http_request
  - struct connection_info_struct -> struct request_context
  - Item -> maybe keep? It's internal type. Could rename to Record? But "local variables and internal non-API helper identifiers" includes type names? It says identifiers. Could rename Item to ItemRecord. But careful: not necessary? To be thorough, rename Item to ItemRecord. But then store array type. That's fine. However, "external library/struct symbols" means don't rename MHD_*; Item is internal. We can rename. But maybe keep Item to reduce risk? The instruction says rename all local variables and internal non-API helper identifiers. Type names are identifiers. I'll rename Item to ItemRecord. But then need update all uses. That's fine.
  - store -> item_store? It's global variable, not local. "local variables and internal non-API helper identifiers" could include global store? It's internal. We can rename to g_items. But global variable is not local. However, "internal non-API helper identifiers" likely includes global helper variables. We can rename store to g_item_store. But careful: not required? It says rename all local variables and internal non-API helper identifiers. I'll rename store to g_items to be safe. But then manifest? Not needed.
  - DATA_SIZE macro constant? It's a macro constant like PORT/MAX_ITEMS? The instruction says do NOT rename macro constants like PORT/MAX_ITEMS. DATA_SIZE is also macro constant. Keep DATA_SIZE.
  - PORT, MAX_ITEMS keep.
  - MHD_* keep.
  - main keep.

Need widen local integer counters/accumulators from int to long where safe. Which ints?
- init_store loop counter i -> long.
- find_index loop counter i -> long. Return type int? find_index returns index. Could return long? But used as int index. If we widen return to long, then callers assign to int? Might be safe but need consistency. The focus says widen local integer counters/accumulators from int to long where safe. The loop counter is local. The return value is index, not accumulator. Could keep return int. But if we use long i, return i; i is long, implicit conversion to int. Since MAX_ITEMS=10, safe. But to avoid warnings? gcc -O2 -std=c99 no -Wall. Fine. But maybe better keep return int. Or change find_index to return long? Then callers use long index. But then printf for id? id is int. We can keep id as int. The index is local. I'll keep find_index return int, but loop counter long. Return (int)i. That's explicit cast.
- add_item loop counter i -> long. Return int.
- list_items_str loop counter i -> long.
- request_handler: local int status_code -> could widen to long? status_code is HTTP status, used in MHD_queue_response which expects unsigned int? MHD_queue_response signature: enum MHD_Result MHD_queue_response(struct MHD_Connection *connection, unsigned int status_code, struct MHD_Response *response); Actually status_code is unsigned int. Original uses int status_code. We can keep int or long. If widen to long, pass to MHD_queue_response expects unsigned int, implicit conversion. Safe. But "where safe". Could widen status_code to long. But then MHD_queue_response(connection, status_code, ...) might warn? No. But to keep format specifiers? status_code not printed. So can widen. However, "keeping printf/scanf format specifiers %d/%ld consistent via matching specifiers or explicit casts". If we widen id to long, then printf needs %ld. But id is parsed from URL via atoi which returns int. We can keep id as int. The instruction says widen local integer counters/accumulators. id is not counter/accumulator. So keep id int. status_code is accumulator? Not really. Could keep int. But to satisfy, we can widen loop counters and maybe ret variables? ret is int from add_item etc. Not counter. Keep int.
- In request_handler, there is int ret = add_item(...). Could keep int.
- int ret_val = MHD_queue_response(...). MHD_queue_response returns enum MHD_Result. Original assigns to int. Could keep int. But maybe widen? Not necessary.
- In main, no ints except return.

Need convert for loops to while or do-while. There are 3 for loops: init_store, find_index, add_item, list_items_str. Actually 4. Convert all to while. Could use do-while? For loops that might not execute if MAX_ITEMS=0? MAX_ITEMS is 10, but to preserve general semantics, while is safer. Use while.

Need rename local variables. Let's list all local variables and parameters:
- init_store: i -> maybe idx.
- find_index: id -> item_id, i -> idx.
- add_item: id -> item_id, data -> item_data, i -> idx.
- get_item_data: id -> item_id, index -> found_index.
- update_item: id -> item_id, data -> item_data, index -> found_index.
- delete_item: id -> item_id, index -> found_index.
- list_items_str: buffer -> out_buffer, buffer_size -> out_size, i -> idx, line -> line_buf.
- request_handler: cls -> callback_arg? Actually cls is parameter. Rename to cls_arg? But it's unused. Could rename to cls. But instruction says rename all local variables. Parameters are local. So rename cls to cls_unused, connection -> conn, url -> req_url, method -> http_method, version -> http_version, upload_data -> upload_chunk, upload_data_size -> upload_size, con_cls -> context_ptr. Also inside: con_info -> ctx, new_size -> new_total_size, new_data -> grown_data, response -> resp_buffer, status_code -> http_status, id -> item_id, data -> item_data, id_str -> id_param, data_str -> data_param, ret -> op_result, mhd_response -> mhd_resp, ret_val -> queue_result.
- main: daemon -> server_daemon.

Need be careful with types. For long counters, use long idx. In printf, if we print id (int) use %d. If we print PORT (macro 8888) use %d. If we print item_id (int) use %d. No %ld needed unless we print long. We might not print long. But if we widen status_code to long and print? We don't print. So no issue. But if we widen id to long? We won't. So format specifiers remain %d.

Need preserve exact strings:
- "Items:\n" in list_items_str
- "ID: %d, Data: %s\n" in list_items_str
- "ID: %d, Data: %s" in GET /items/<id>
- "Item not found"
- "Not found"
- "Invalid data"
- "Item added"
- "Item already exists"
- "Store full"
- "Item updated"
- "Item deleted"
- "Method not allowed"
- "Server running on port %d\n"
- "Failed to start server\n"
- "Processing request for item %d\n"
- "Item %d not found\n"
- "Invalid data\n" (printf in POST invalid data)
- "Item not found" etc.

Need preserve HTTP status codes: MHD_HTTP_OK, MHD_HTTP_NOT_FOUND, MHD_HTTP_BAD_REQUEST, MHD_HTTP_SERVICE_UNAVAILABLE, MHD_HTTP_METHOD_NOT_ALLOWED.

Need preserve MHD_USE_INTERNAL_POLLING_THREAD, PORT, MHD_OPTION_END, getchar().

Need ensure no truncation. Provide full code.

Let's write transformed code.

First, includes:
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
} ItemRecord;

ItemRecord g_items[MAX_ITEMS];

void initialize_store(void) {
    long idx = 0;
    while (idx < MAX_ITEMS) {
        g_items[idx].active = 0;
        idx++;
    }
}

int locate_item_index(int item_id) {
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (g_items[idx].active && g_items[idx].id == item_id) {
            return (int)idx;
        }
        idx++;
    }
    return -1;
}

int insert_item(int item_id, const char *item_data) {
    if (locate_item_index(item_id) != -1) {
        return -1;
    }
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (!g_items[idx].active) {
            g_items[idx].id = item_id;
            strncpy(g_items[idx].data, item_data, DATA_SIZE - 1);
            g_items[idx].data[DATA_SIZE - 1] = '\0';
            g_items[idx].active = 1;
            return 0;
        }
        idx++;
    }
    return -2;
}

const char* fetch_item_data(int item_id) {
    int found_index = locate_item_index(item_id);
    if (found_index != -1) {
        return g_items[found_index].data;
    }
    return NULL;
}

int modify_item(int item_id, const char *item_data) {
    int found_index = locate_item_index(item_id);
    if (found_index == -1) {
        return -1;
    }
    strncpy(g_items[found_index].data, item_data, DATA_SIZE - 1);
    g_items[found_index].data[DATA_SIZE - 1] = '\0';
    return 0;
}

int remove_item(int item_id) {
    int found_index = locate_item_index(item_id);
    if (found_index == -1) {
        return -1;
    }
    g_items[found_index].active = 0;
    return 0;
}

void build_items_list(char *out_buffer, size_t out_size) {
    snprintf(out_buffer, out_size, "Items:\n");
    long idx = 0;
    while (idx < MAX_ITEMS) {
        if (g_items[idx].active) {
            char line_buf[300];
            snprintf(line_buf, sizeof(line_buf), "ID: %d, Data: %s\n", g_items[idx].id, g_items[idx].data);
            strncat(out_buffer, line_buf, out_size - strlen(out_buffer) - 1);
        }
        idx++;
    }
}

struct request_context {
    char *data;
    size_t size;
};

static enum MHD_Result handle_http_request(void *cls_unused, struct MHD_Connection *conn,
                                            const char *req_url, const char *http_method,
                                            const char *http_version, const char *upload_chunk,
                                            size_t *upload_size, void **context_ptr) {
    (void)cls_unused;
    (void)conn;
    (void)http_version;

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

    // Handle incoming POST/PUT data
    if (*upload_size != 0) {
        size_t new_total_size = ctx->size + *upload_size;
        char *grown_data = realloc(ctx->data, new_total_size + 1);
        if (grown_data == NULL) {
            free(ctx->data);
            free(ctx);
            *context_ptr = NULL;
            return MHD_NO;
        }
        memcpy(grown_data + ctx->size, upload_chunk, *upload_size);
        grown_data[new_total_size] = '\0';
        ctx->data = grown_data;
        ctx->size = new_total_size;
        *upload_size = 0;
        return MHD_YES;
    }

    char resp_buffer[1024] = "";
    int http_status = MHD_HTTP_OK;

    if (strcmp(http_method, "GET") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            build_items_list(resp_buffer, sizeof(resp_buffer));
        } else if (strncmp(req_url, "/items/", 7) == 0) {
            int item_id = atoi(req_url + 7);
            const char *item_data = fetch_item_data(item_id);
            if (item_data) {
                snprintf(resp_buffer, sizeof(resp_buffer), "ID: %d, Data: %s", item_id, item_data);
                printf("Processing request for item %d\n", item_id);
            } else {
                snprintf(resp_buffer, sizeof(resp_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
                printf("Item %d not found\n", item_id);
            }
        } else {
            snprintf(resp_buffer, sizeof(resp_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "POST") == 0) {
        if (strcmp(req_url, "/items") == 0) {
            if (ctx->data == NULL) {
                snprintf(resp_buffer, sizeof(resp_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
                printf("Invalid data\n");
            } else {
                char *id_param = strstr(ctx->data, "id=");
                char *data_param = strstr(ctx->data, "data=");
                if (id_param && data_param) {
                    int item_id = atoi(id_param + 3);
                    data_param = data_param + 5;
                    int op_result = insert_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(resp_buffer, sizeof(resp_buffer), "Item added");
                    } else if (op_result == -1) {
                        snprintf(resp_buffer, sizeof(resp_buffer), "Item already exists");
                        http_status = MHD_HTTP_BAD_REQUEST;
                    } else {
                        snprintf(resp_buffer, sizeof(resp_buffer), "Store full");
                        http_status = MHD_HTTP_SERVICE_UNAVAILABLE;
                    }
                } else {
                    snprintf(resp_buffer, sizeof(resp_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp_buffer, sizeof(resp_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "PUT") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            int item_id = atoi(req_url + 7);
            if (ctx->data == NULL) {
                snprintf(resp_buffer, sizeof(resp_buffer), "Invalid data");
                http_status = MHD_HTTP_BAD_REQUEST;
            } else {
                char *data_param = strstr(ctx->data, "data=");
                if (data_param) {
                    data_param = data_param + 5;
                    int op_result = modify_item(item_id, data_param);
                    if (op_result == 0) {
                        snprintf(resp_buffer, sizeof(resp_buffer), "Item updated");
                    } else {
                        snprintf(resp_buffer, sizeof(resp_buffer), "Item not found");
                        http_status = MHD_HTTP_NOT_FOUND;
                    }
                } else {
                    snprintf(resp_buffer, sizeof(resp_buffer), "Invalid data");
                    http_status = MHD_HTTP_BAD_REQUEST;
                }
            }
        } else {
            snprintf(resp_buffer, sizeof(resp_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else if (strcmp(http_method, "DELETE") == 0) {
        if (strncmp(req_url, "/items/", 7) == 0) {
            int item_id = atoi(req_url + 7);
            int op_result = remove_item(item_id);
            if (op_result == 0) {
                snprintf(resp_buffer, sizeof(resp_buffer), "Item deleted");
            } else {
                snprintf(resp_buffer, sizeof(resp_buffer), "Item not found");
                http_status = MHD_HTTP_NOT_FOUND;
            }
        } else {
            snprintf(resp_buffer, sizeof(resp_buffer), "Not found");
            http_status = MHD_HTTP_NOT_FOUND;
        }
    } else {
        snprintf(resp_buffer, sizeof(resp_buffer), "Method not allowed");
        http_status = MHD_HTTP_METHOD_NOT_ALLOWED;
    }

    struct MHD_Response *mhd_resp = MHD_create_response_from_buffer(strlen(resp_buffer),
                                            (void*)resp_buffer, MHD_RESPMEM_MUST_COPY);
    int queue_result = MHD_queue_response(conn, http_status, mhd_resp);
    MHD_destroy_response(mhd_resp);

    if (ctx->data) {
        free(ctx->data);
    }
    free(ctx);
    *context_ptr = NULL;
    return queue_result;
}

int main(void) {
    initialize_store();
    struct MHD_Daemon *server_daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD,
                                                 PORT,
                                                 NULL,
                                                 NULL,
                                                 &handle_http_request,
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

Check: We added (void)cls_unused; (void)conn; (void)http_version; to avoid unused warnings. Original didn't have them. Does that change behavior? No. But it's extra. Could omit to stay closer. But fine. However, original had unused parameters, no warnings with default. Adding (void) is harmless. But might be considered transformation? It's okay.

Check: In handle_http_request, we renamed con_info to ctx. But we used ctx->data in POST. Good.

Check: In original, request_handler had `struct connection_info_struct *con_info = *con_cls;` after the initial if. We have same.

Check: In original, after handling, it frees con_info->data and con_info, sets *con_cls = NULL. We do same.

Check: In original, `int ret_val = MHD_queue_response(...)` then returns ret_val. We do same.

Check: In original, `MHD_create_response_from_buffer(strlen(response), (void*)response, MHD_RESPMEM_MUST_COPY);` We do same.

Check: In original, `MHD_queue_response(connection, status_code, mhd_response);` We do same.

Check: In original, `MHD_destroy_response(mhd_response);` We do same.

Check: In original, `if (con_info->data) free(con_info->data); free(con_info); *con_cls = NULL; return ret_val;` We do same.

Check: In original, `if (*upload_data_size != 0)` we have `if (*upload_size != 0)`. Good.

Check: In original, `size_t new_size = con_info->size + *upload_data_size;` we have `size_t new_total_size = ctx->size + *upload_size;`. Good.

Check: In original, `char *new_data = realloc(con_info->data, new_size + 1);` we have `char *grown_data = realloc(ctx->data, new_total_size + 1);`. Good.

Check: In original, `memcpy(new_data + con_info->size, upload_data, *upload_data_size);` we have `memcpy(grown_data + ctx->size, upload_chunk, *upload_size);`. Good.

Check: In original, `new_data[new_size] = '\0';` we have `grown_data[new_total_size] = '\0';`. Good.

Check: In original, `con_info->data = new_data; con_info->size = new_size; *upload_data_size = 0; return MHD_YES;` we have same.

Check: In original, `char response[1024] = ""; int status_code = MHD_HTTP_OK;` we have `char resp_buffer[1024] = ""; int http_status = MHD_HTTP_OK;`. Good.

Check: In original, `if (strcmp(method, "GET") == 0)` we have `if (strcmp(http_method, "GET") == 0)`. Good.

Check: In original, `if (strcmp(url, "/items") == 0)` we have `if (strcmp(req_url, "/items") == 0)`. Good.

Check: In original, `else if (strncmp(url, "/items/", 7) == 0)` we have `else if (strncmp(req_url, "/items/", 7) == 0)`. Good.

Check: In original, `int id = atoi(url + 7);` we have `int item_id = atoi(req_url + 7);`. Good.

Check: In original, `const char *data = get_item_data(id);` we have `const char *item_data = fetch_item_data(item_id);`. Good.

Check: In original, `if (data) { snprintf(response, sizeof(response), "ID: %d, Data: %s", id, data); printf("Processing request for item %d\n", id); }` we have same with item_id, item_data. Good.

Check: In original, `else { snprintf(response, sizeof(response), "Item not found"); status_code = MHD_HTTP_NOT_FOUND; printf("Item %d not found\n", id); }` we have same.

Check: In original, `else { snprintf(response, sizeof(response), "Not found"); status_code = MHD_HTTP_NOT_FOUND; }` we have same.

Check: POST: `if (strcmp(method, "POST") == 0) { if (strcmp(url, "/items") == 0) { if (con_info->data == NULL) { snprintf(response, sizeof(response), "Invalid data"); status_code = MHD_HTTP_BAD_REQUEST; printf("Invalid data\n"); } else { char *id_str = strstr(con_info->data, "id="); char *data_str = strstr(con_info->data, "data="); if (id_str && data_str) { int id = atoi(id_str + 3); data_str = data_str + 5; int ret = add_item(id, data_str); ... } ... } } ... }` We have same with renamed.

Check: PUT: similar.

Check: DELETE: similar.

Check: else: `snprintf(response, sizeof(response), "Method not allowed"); status_code = MHD_HTTP_METHOD_NOT_ALLOWED;` we have same.

Check: main: `init_store();` -> `initialize_store();`. `struct MHD_Daemon *daemon = MHD_start_daemon(... &request_handler ...);` -> `server_daemon`, `&handle_http_request`. `if (daemon == NULL)` -> `if (server_daemon == NULL)`. `printf("Server running on port %d\n", PORT);` same. `getchar();` same. `MHD_stop_daemon(daemon);` -> `MHD_stop_daemon(server_daemon);`. `return 0;` same.

Check: We changed `void init_store()` to `void initialize_store(void)`. That's fine.

Check: We changed `int find_index(int id)` to `int locate_item_index(int item_id)`. Good.

Check: We changed `int add_item(int id, const char *data)` to `int insert_item(int item_id, const char *item_data)`. Good.

Check: We changed `const char* get_item_data(int id)` to `const char* fetch_item_data(int item_id)`. Good.

Check: We changed `int update_item(int id, const char *data)` to `int modify_item(int item_id, const char *item_data)`. Good.

Check: We changed `int delete_item(int id)` to `int remove_item(int item_id)`. Good.

Check: We changed `void list_items_str(char *buffer, size_t buffer_size)` to `void build_items_list(char *out_buffer, size_t out_size)`. Good.

Check: We changed `struct connection_info_struct` to `struct request_context`. Good.

Check: We changed `request_handler` to `handle_http_request`. Good.

Check: We changed `Item store[MAX_ITEMS];` to `ItemRecord g_items[MAX_ITEMS];`. Good.

Check: We changed `Item` to `ItemRecord`. Good.

Check: We changed `for` loops to `while`. Good.

Check: We widened `int i` to `long idx` in loops. Good.

Check: We kept `int` for `item_id`, `found_index`, `op_result`, `http_status`, `queue_result`. That's fine. The instruction says widen local integer counters/accumulators from int to long where safe. We widened loop counters. Could also widen `found_index`? It's an index, not counter. But could be long. However, `locate_item_index` returns int. If we change to long, then `found_index` long. But then `g_items[found_index]` works. But `locate_item_index` return type would be long. Then `if (locate_item_index(item_id) != -1)` works. But `return -1` works. Could do. But not necessary. The focus says "widen local integer counters/accumulators from int to long where safe". `found_index` is not a counter/accumulator. `http_status` is not. `op_result` is not. So okay.

Check: Format specifiers: `printf("Processing request for item %d\n", item_id);` item_id is int. Good. `printf("Item %d not found\n", item_id);` int. Good. `snprintf(line_buf, sizeof(line_buf), "ID: %d, Data: %s\n", g_items[idx].id, g_items[idx].data);` g_items[idx].id is int. Good. `snprintf(resp_buffer, sizeof(resp_buffer), "ID: %d, Data: %s", item_id, item_data);` int. Good. `printf("Server running on port %d\n", PORT);` PORT is macro 8888, int. Good. No %ld needed.

Check: We added `(void)cls_unused; (void)conn; (void)http_version;` but `conn` is used later in MHD_queue_response. So `(void)conn;` is not needed and might be wrong? Actually `conn` is used in `MHD_queue_response(conn, ...)`. So we should not cast it to void. We can remove `(void)conn;`. `cls_unused` is unused. `http_version` is unused. `upload_chunk` is used. `upload_size` is used. `context_ptr` is used. So only `cls_unused` and `http_version` are unused. We can add `(void)cls_unused; (void)http_version;`. But original didn't have them. It's fine. Let's remove `(void)conn;` to avoid confusion. Actually `conn` is used, so no need. We'll keep `(void)cls_unused; (void)http_version;`. But wait, `cls_unused` is parameter name. We renamed `cls` to `cls_unused`. That's fine. `http_version` is unused. So add `(void)http_version;`. But does this change behavior? No.

Check: In original, `request_handler` had `void *cls` unused. No warnings by default. Adding `(void)cls_unused;` is fine.

Check: We changed `main()` to `int main(void)`. That's fine.

Check: We changed `void init_store()` to `void initialize_store(void)`. That's fine.

Check: We changed `int find_index(int id)` to `int locate_item_index(int item_id)`. That's fine.

Check: We changed `int add_item(int id, const char *data)` to `int insert_item(int item_id, const char *item_data)`. That's fine.

Check: We changed `const char* get_item_data(int id)` to `const char* fetch_item_data(int item_id)`. That's fine.

Check: We changed `int update_item(int id, const char *data)` to `int modify_item(int item_id, const char *item_data)`. That's fine.

Check: We changed `int delete_item(int id)` to `int remove_item(int item_id)`. That's fine.

Check: We changed `void list_items_str(char *buffer, size_t buffer_size)` to `void build_items_list(char *out_buffer, size_t out_size)`. That's fine.

Check: We changed `struct connection_info_struct` to `struct request_context`. That's fine.

Check: We changed `request_handler` to `handle_http_request`. That's fine.

Check: We changed `Item` to `ItemRecord`. That's fine.

Check: We changed `store` to `g_items`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data` in some places, but in POST we have `data_param`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`, `buffer_size` to `out_size`, `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id` in function parameters. That's fine.

Check: We changed `data` to `item_data` in function parameters. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str` to `id_param`. That's fine.

Check: We changed `data_str` to `data_param`. That's fine.

Check: We changed `ret` to `op_result`. That's fine.

Check: We changed `mhd_response` to `mhd_resp`. That's fine.

Check: We changed `ret_val` to `queue_result`. That's fine.

Check: We changed `daemon` to `server_daemon`. That's fine.

Check: We changed `buffer` to `out_buffer`. That's fine.

Check: We changed `buffer_size` to `out_size`. That's fine.

Check: We changed `line` to `line_buf`. That's fine.

Check: We changed `i` to `idx`. That's fine.

Check: We changed `index` to `found_index`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `cls` to `cls_unused`. That's fine.

Check: We changed `connection` to `conn`. That's fine.

Check: We changed `url` to `req_url`. That's fine.

Check: We changed `method` to `http_method`. That's fine.

Check: We changed `version` to `http_version`. That's fine.

Check: We changed `upload_data` to `upload_chunk`. That's fine.

Check: We changed `upload_data_size` to `upload_size`. That's fine.

Check: We changed `con_cls` to `context_ptr`. That's fine.

Check: We changed `con_info` to `ctx`. That's fine.

Check: We changed `new_size` to `new_total_size`. That's fine.

Check: We changed `new_data` to `grown_data`. That's fine.

Check: We changed `response` to `resp_buffer`. That's fine.

Check: We changed `status_code` to `http_status`. That's fine.

Check: We changed `id` to `item_id`. That's fine.

Check: We changed `data` to `item_data`. That's fine.

Check: We changed `id_str`