#include <stdio.h>
#include <string.h>
#include "type.h"

extern A_NODE *root;

/* Search global function declarations */
static A_ID *find_function(const char *name)
{
    A_ID *id = (A_ID *)root->clink;

    while (id != NIL) {
        if (id->kind == ID_FUNC &&
            id->name != NIL &&
            strcmp(id->name, name) == 0)
            return id;

        id = id->link;
    }

    return NIL;
}

/* Conservative signature compatibility check */
static int same_signature(A_TYPE *a, A_TYPE *b)
{
    A_ID *p;
    A_ID *q;

    if (!a || !b ||
        a->kind != T_FUNC ||
        b->kind != T_FUNC)
        return 0;

    if (a->element_type != b->element_type)
        return 0;

    p = a->field;
    q = b->field;

    while (p && q) {
        if (p->type != q->type)
            return 0;

        p = p->link;
        q = q->link;
    }

    return p == NIL && q == NIL;
}

/* Replace a selected function reference */
int poc_rewrite_call(A_NODE *node)
{
    A_NODE *callee;
    A_ID *original;
    A_ID *decoy;

    if (!node || node->name != N_EXP_FUNCTION_CALL)
        return 0;

    callee = node->llink;

    if (!callee || callee->name != N_EXP_IDENT)
        return 0;

    original = (A_ID *)callee->clink;

    if (!original || !original->name ||
        original->kind != ID_FUNC)
        return 0;

    if (strcmp(original->name, "get_status") != 0)
        return 0;

    decoy = find_function("mock_status");

    if (!decoy ||
        !same_signature(original->type, decoy->type))
        return 0;

    callee->clink = (A_NODE *)decoy;

    printf("[AST REWRITE] %s -> %s\n",
           original->name, decoy->name);

    return 1;
}
