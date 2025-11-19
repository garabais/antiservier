#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <stddef.h>

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_ERROR
} log_level_t;

typedef struct {
    int port;
    int num_threads;
    int log_level;
    void (*log_fn)(int level, const char *msg);
    void *(*alloc_fn)(size_t size);
    void (*free_fn)(void *ptr);
} server_opts_t;

typedef struct server server_t;
typedef struct request request_t;
typedef struct response response_t;

typedef void (*route_handler_t)(request_t *req, response_t *res);

/**
 * Create a new server instance with the given options.
 * If opts is NULL, default options are used (port 8080, 1 thread).
 */
server_t *server_create(server_opts_t *opts);

/**
 * Add a route handler for a specific method and path.
 */
void server_add_route(server_t *server, const char *method, const char *path, route_handler_t handler);

/**
 * Start the server. This function blocks.
 */
void server_start(server_t *server);

/**
 * Free the server instance.
 */
void server_free(server_t *server);

// Request accessors
const char *request_get_method(request_t *req);
const char *request_get_path(request_t *req);

// Response modifiers
void response_set_status(response_t *res, int status, const char *status_text);
void response_set_body(response_t *res, const char *body);
void response_set_header(response_t *res, const char *key, const char *value);

#endif // WEBSERVER_H
