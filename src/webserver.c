#include "webserver.h"
#include "threadpool.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <assert.h>
#include <stdarg.h>

#define BUFFER_SIZE 4096
#define MAX_HEADERS 50
#define MAX_ROUTES 100

typedef struct {
    char *method;
    char *path;
    route_handler_t handler;
} route_t;

struct server {
    server_opts_t opts;
    int server_fd;
    route_t routes[MAX_ROUTES];
    int num_routes;
    thread_pool_t *pool;
};

struct request {
    char method[16];
    char path[256];
    // Simplified: no headers or body parsing for the demo yet, just method/path
};

struct response {
    int status;
    char status_text[32];
    char body[BUFFER_SIZE]; // Fixed buffer for simplicity in this version
    char headers[BUFFER_SIZE];
};

typedef struct {
    server_t *server;
    int client_fd;
} client_context_t;

// Default allocators
static void *default_alloc(size_t size) {
    return malloc(size);
}

static void default_free(void *ptr) {
    free(ptr);
}

static void default_log(int level, const char *msg) {
    const char *level_str = "INFO";
    if (level == LOG_DEBUG) level_str = "DEBUG";
    else if (level == LOG_ERROR) level_str = "ERROR";
    printf("[%s] %s\n", level_str, msg);
}

server_t *server_create(server_opts_t *opts) {
    // Use temporary alloc to create the server struct, then use the provided one?
    // Actually, we can't use the provided one before we have the struct if we store it there.
    // But we can just use malloc for the server struct itself if we want, or use the opts->alloc_fn if provided.
    // But opts is passed in.
    
    void *(*alloc)(size_t) = (opts && opts->alloc_fn) ? opts->alloc_fn : default_alloc;
    server_t *server = (server_t *)alloc(sizeof(server_t));
    if (!server) return NULL;

    if (opts) {
        server->opts = *opts;
    } else {
        server->opts.port = 8080;
        server->opts.num_threads = 1;
        server->opts.log_level = LOG_INFO;
        server->opts.log_fn = NULL;
        server->opts.alloc_fn = NULL;
        server->opts.free_fn = NULL;
    }

    // Set defaults if NULL
    if (!server->opts.log_fn) server->opts.log_fn = default_log;
    if (!server->opts.alloc_fn) server->opts.alloc_fn = default_alloc;
    if (!server->opts.free_fn) server->opts.free_fn = default_free;

    server->server_fd = -1;
    server->num_routes = 0;
    
    if (server->opts.num_threads > 1) {
        server->pool = tp_create(server->opts.num_threads);
        if (!server->pool) {
            server->opts.log_fn(LOG_ERROR, "Failed to create thread pool");
            // Fallback or fail? Let's fail for now or just run single threaded?
            // Let's fail to be explicit.
            server->opts.free_fn(server);
            return NULL;
        }
    } else {
        server->pool = NULL;
    }

    return server;
}

void server_add_route(server_t *server, const char *method, const char *path, route_handler_t handler) {
    if (server->num_routes >= MAX_ROUTES) {
        server->opts.log_fn(LOG_ERROR, "Max routes reached");
        return;
    }
    // We should duplicate strings using the custom allocator
    size_t mlen = strlen(method) + 1;
    size_t plen = strlen(path) + 1;
    
    char *m = (char *)server->opts.alloc_fn(mlen);
    char *p = (char *)server->opts.alloc_fn(plen);
    
    strcpy(m, method);
    strcpy(p, path);

    server->routes[server->num_routes].method = m;
    server->routes[server->num_routes].path = p;
    server->routes[server->num_routes].handler = handler;
    server->num_routes++;
}

static void handle_client(server_t *server, int client_fd) {
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
    if (bytes_read < 0) {
        server->opts.log_fn(LOG_ERROR, "Failed to read from client");
        close(client_fd);
        return;
    }
    buffer[bytes_read] = '\0';

    // Simple parsing
    request_t req;
    sscanf(buffer, "%s %s", req.method, req.path);

    server->opts.log_fn(LOG_INFO, buffer); // Log the raw request for debug

    response_t res;
    res.status = 404;
    strcpy(res.status_text, "Not Found");
    res.body[0] = '\0';
    res.headers[0] = '\0';

    // Find route
    int found = 0;
    for (int i = 0; i < server->num_routes; i++) {
        if (strcmp(req.method, server->routes[i].method) == 0 &&
            strcmp(req.path, server->routes[i].path) == 0) {
            server->routes[i].handler(&req, &res);
            found = 1;
            break;
        }
    }

    if (!found) {
        sprintf(res.body, "404 Not Found");
    }

    // Send response
    char response_buffer[BUFFER_SIZE * 2];
    int len = snprintf(response_buffer, sizeof(response_buffer),
             "HTTP/1.1 %d %s\r\n"
             "Content-Length: %lu\r\n"
             "Connection: close\r\n"
             "%s"
             "\r\n"
             "%s",
             res.status, res.status_text,
             strlen(res.body),
             res.headers,
             res.body);

    write(client_fd, response_buffer, len);
    close(client_fd);
}

static void worker_handler(void *arg) {
    client_context_t *ctx = (client_context_t *)arg;
    handle_client(ctx->server, ctx->client_fd);
    free(ctx);
}

void server_start(server_t *server) {
    server->server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->server_fd < 0) {
        server->opts.log_fn(LOG_ERROR, "Failed to create socket");
        return;
    }

    int opt = 1;
    setsockopt(server->server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(server->opts.port);

    if (bind(server->server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        server->opts.log_fn(LOG_ERROR, "Failed to bind");
        return;
    }

    if (listen(server->server_fd, 10) < 0) {
        server->opts.log_fn(LOG_ERROR, "Failed to listen");
        return;
    }

    char msg[64];
    snprintf(msg, sizeof(msg), "Server listening on port %d", server->opts.port);
    server->opts.log_fn(LOG_INFO, msg);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server->server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            server->opts.log_fn(LOG_ERROR, "Failed to accept");
            continue;
        }

        if (server->pool) {
            client_context_t *ctx = (client_context_t *)server->opts.alloc_fn(sizeof(client_context_t));
            if (ctx) {
                ctx->server = server;
                ctx->client_fd = client_fd;
                tp_add_work(server->pool, worker_handler, ctx);
            } else {
                server->opts.log_fn(LOG_ERROR, "Failed to allocate client context");
                close(client_fd);
            }
        } else {
            handle_client(server, client_fd);
        }
    }
}

void server_free(server_t *server) {
    if (!server) return;
    
    if (server->pool) {
        tp_destroy(server->pool);
    }

    for (int i = 0; i < server->num_routes; i++) {
        server->opts.free_fn(server->routes[i].method);
        server->opts.free_fn(server->routes[i].path);
    }
    if (server->server_fd >= 0) {
        close(server->server_fd);
    }
    // Copy free_fn before freeing server struct if we allocated it with it?
    // Yes, we need to use the free_fn that was stored.
    void (*free_fn)(void *) = server->opts.free_fn;
    free_fn(server);
}

const char *request_get_method(request_t *req) {
    return req->method;
}

const char *request_get_path(request_t *req) {
    return req->path;
}

void response_set_status(response_t *res, int status, const char *status_text) {
    res->status = status;
    strncpy(res->status_text, status_text, sizeof(res->status_text) - 1);
}

void response_set_body(response_t *res, const char *body) {
    strncpy(res->body, body, sizeof(res->body) - 1);
}

void response_set_header(response_t *res, const char *key, const char *value) {
    // Simple append
    char line[128];
    snprintf(line, sizeof(line), "%s: %s\r\n", key, value);
    strncat(res->headers, line, sizeof(res->headers) - strlen(res->headers) - 1);
}
