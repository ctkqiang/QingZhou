#include "../include/qingzhou.h"
#include <string.h>
#include <stdlib.h>

typedef struct qz_router_node {
    char *prefix;
    qz_handler_t handler;
    struct qz_router_node **children;
    int child_count;
    bool is_param;
    char *param_name;
} qz_router_node_t;

typedef struct {
    qz_router_node_t *root;
} qz_router_t;

void* qz_router_new() {
    qz_router_t *router = (qz_router_t *)malloc(sizeof(qz_router_t));
    if (!router) {
        return NULL;
    }
    router->root = (qz_router_node_t *)malloc(sizeof(qz_router_node_t));
    if (!router->root) {
        free(router);
        return NULL;
    }
    router->root->prefix = strdup("");
    router->root->handler = NULL;
    router->root->children = NULL;
    router->root->child_count = 0;
    router->root->is_param = false;
    router->root->param_name = NULL;
    return router;
}

static qz_router_node_t* qz_router_find_child(qz_router_node_t *node, const char *prefix) {
    for (int i = 0; i < node->child_count; i++) {
        if (strcmp(node->children[i]->prefix, prefix) == 0) {
            return node->children[i];
        }
    }
    return NULL;
}

static qz_router_node_t* qz_router_add_child(qz_router_node_t *node, const char *prefix, bool is_param, const char *param_name) {
    qz_router_node_t *child = (qz_router_node_t *)malloc(sizeof(qz_router_node_t));
    if (!child) {
        return NULL;
    }
    child->prefix = strdup(prefix);
    child->handler = NULL;
    child->children = NULL;
    child->child_count = 0;
    child->is_param = is_param;
    child->param_name = is_param ? strdup(param_name) : NULL;
    node->children = (qz_router_node_t **)realloc(node->children, sizeof(qz_router_node_t *) * (node->child_count + 1));
    if (!node->children) {
        free(child->prefix);
        if (child->param_name) {
            free(child->param_name);
        }
        free(child);
        return NULL;
    }
    node->children[node->child_count] = child;
    node->child_count++;
    return child;
}

static int qz_router_split_path(const char *path, char ***parts) {
    int count = 0;
    const char *p = path;
    while (*p) {
        if (*p == '/') {
            count++;
        }
        p++;
    }
    *parts = (char **)malloc(sizeof(char *) * (count + 1));
    if (!*parts) {
        return 0;
    }
    count = 0;
    p = path;
    const char *start = p;
    while (*p) {
        if (*p == '/') {
            if (p > start) {
                int len = p - start;
                (*parts)[count] = (char *)malloc(len + 1);
                if (!(*parts)[count]) {
                    for (int i = 0; i < count; i++) {
                        free((*parts)[i]);
                    }
                    free(*parts);
                    return 0;
                }
                strncpy((*parts)[count], start, len);
                (*parts)[count][len] = '\0';
                count++;
            }
            start = p + 1;
        }
        p++;
    }
    if (p > start) {
        int len = p - start;
        (*parts)[count] = (char *)malloc(len + 1);
        if (!(*parts)[count]) {
            for (int i = 0; i < count; i++) {
                free((*parts)[i]);
            }
            free(*parts);
            return 0;
        }
        strncpy((*parts)[count], start, len);
        (*parts)[count][len] = '\0';
        count++;
    }
    return count;
}

void qz_router_add(void *router, const char *method, const char *path, qz_handler_t handler) {
    qz_router_t *r = (qz_router_t *)router;
    if (!r || !path || !handler) {
        return;
    }
    char **parts;
    int part_count = qz_router_split_path(path, &parts);
    if (part_count == 0) {
        return;
    }
    qz_router_node_t *current = r->root;
    for (int i = 0; i < part_count; i++) {
        char *part = parts[i];
        qz_router_node_t *child = NULL;
        if (part[0] == ':') {
            for (int j = 0; j < current->child_count; j++) {
                if (current->children[j]->is_param) {
                    child = current->children[j];
                    break;
                }
            }
            if (!child) {
                child = qz_router_add_child(current, "param", true, part + 1);
            }
        } else {
            child = qz_router_find_child(current, part);
            if (!child) {
                child = qz_router_add_child(current, part, false, NULL);
            }
        }
        if (!child) {
            for (int j = 0; j < part_count; j++) {
                free(parts[j]);
            }
            free(parts);
            return;
        }
        current = child;
    }
    current->handler = handler;
    for (int i = 0; i < part_count; i++) {
        free(parts[i]);
    }
    free(parts);
}

int qz_router_find(void *router, const char *method, const char *path, qz_handler_t *handler, char **params) {
    qz_router_t *r = (qz_router_t *)router;
    if (!r || !path || !handler) {
        return -1;
    }
    char **parts;
    int part_count = qz_router_split_path(path, &parts);
    if (part_count == 0) {
        return -1;
    }
    qz_router_node_t *current = r->root;
    int param_index = 0;
    for (int i = 0; i < part_count; i++) {
        char *part = parts[i];
        qz_router_node_t *child = NULL;
        child = qz_router_find_child(current, part);
        if (!child) {
            for (int j = 0; j < current->child_count; j++) {
                if (current->children[j]->is_param) {
                    child = current->children[j];
                    if (params && param_index < 10) {
                        params[param_index] = strdup(part);
                        param_index++;
                    }
                    break;
                }
            }
        }
        if (!child) {
            for (int j = 0; j < part_count; j++) {
                free(parts[j]);
            }
            free(parts);
            return -1;
        }
        current = child;
    }
    if (!current->handler) {
        for (int j = 0; j < part_count; j++) {
            free(parts[j]);
        }
        free(parts);
        return -1;
    }
    *handler = current->handler;
    for (int i = 0; i < part_count; i++) {
        free(parts[i]);
    }
    free(parts);
    return 0;
}
