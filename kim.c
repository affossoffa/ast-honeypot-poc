#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"

#define MAX_SCOPE_DEPTH 128

extern char *yytext;
extern int line_no;
extern int syntax_error;

static A_ID *scope_stack[MAX_SCOPE_DEPTH];
static int scope_depth = 0;

A_TYPE *int_type, *char_type, *void_type, *float_type, *string_type;
A_NODE *root = NIL;
A_ID *current_id = NIL;
int current_level = 0;

A_NODE *makeNode(NODE_NAME, A_NODE *, A_NODE *, A_NODE *);
A_NODE *makeNodeList(NODE_NAME, A_NODE *, A_NODE *);
A_ID *makeIdentifier(char *);
A_ID *makeDummyIdentifier(void);
A_TYPE *makeType(T_KIND);
A_SPECIFIER *makeSpecifier(A_TYPE *, S_KIND);
A_ID *searchIdentifier(char *, A_ID *);
A_ID *searchIdentifierAtCurrentLevel(char *, A_ID *);
A_SPECIFIER *updateSpecifier(A_SPECIFIER *, A_TYPE *, S_KIND);
void checkForwardReference(void);
void setDefaultSpecifier(A_SPECIFIER *);
A_ID *linkDeclaratorList(A_ID *, A_ID *);
A_ID *getIdentifierDeclared(char *);
A_TYPE *getTypeOfStructOrEnumIdentifier(T_KIND, char *, ID_KIND);
A_ID *setDeclaratorInit(A_ID *, A_NODE *);
A_ID *setDeclaratorKind(A_ID *, ID_KIND);
A_ID *setDeclaratorType(A_ID *, A_TYPE *);
A_ID *setDeclaratorElementType(A_ID *, A_TYPE *);
A_ID *setDeclaratorTypeAndKind(A_ID *, A_TYPE *, ID_KIND);
A_ID *setDeclaratorListSpecifier(A_ID *, A_SPECIFIER *);
A_ID *setFunctionDeclaratorSpecifier(A_ID *, A_SPECIFIER *);
A_ID *setFunctionDeclaratorBody(A_ID *, A_NODE *);
A_ID *setParameterDeclaratorSpecifier(A_ID *, A_SPECIFIER *);
A_ID *setStructDeclaratorListSpecifier(A_ID *, A_TYPE *);
A_TYPE *setTypeNameSpecifier(A_TYPE *, A_SPECIFIER *);
A_TYPE *setTypeElementType(A_TYPE *, A_TYPE *);
A_TYPE *setTypeField(A_TYPE *, A_ID *);
A_TYPE *setTypeExpr(A_TYPE *, A_NODE *);
A_TYPE *setTypeAndKindOfDeclarator(A_TYPE *, ID_KIND, A_ID *);
A_TYPE *setTypeStructOrEnumIdentifier(T_KIND, char *, ID_KIND);
BOOLEAN isNotSameFormalParameters(A_ID *, A_ID *);
BOOLEAN isNotSameType(A_TYPE *, A_TYPE *);
BOOLEAN isPointerOrArrayType(A_TYPE *);
void syntax_error_message(int, char *);
void initialize(void);

void enterBlockScope(void)
{
    if (scope_depth >= MAX_SCOPE_DEPTH) {
        fprintf(stderr, "scope depth exceeded\n");
        exit(EXIT_FAILURE);
    }

    scope_stack[scope_depth++] = current_id;
    current_level++;
}

void leaveBlockScope(void)
{
    if (scope_depth <= 0) {
        fprintf(stderr, "scope stack underflow\n");
        exit(EXIT_FAILURE);
    }

    current_id = scope_stack[--scope_depth];
    current_level--;
}

A_NODE *makeNode(NODE_NAME n, A_NODE *a, A_NODE *b, A_NODE *c)
{
    A_NODE *m = malloc(sizeof(A_NODE));
    if (!m) { perror("malloc"); exit(EXIT_FAILURE); }
    m->name = n;
    m->llink = a;
    m->clink = b;
    m->rlink = c;
    m->type = NIL;
    m->line = line_no;
    m->value = 0;
    return m;
}

A_NODE *makeNodeList(NODE_NAME n, A_NODE *a, A_NODE *b)
{
    A_NODE *m, *k;
    if (a == NIL) return makeNode(n, b, NIL, NIL);
    k = a;
    while (k->rlink) k = k->rlink;
    m = malloc(sizeof(A_NODE));
    if (!m) { perror("malloc"); exit(EXIT_FAILURE); }
    m->name = k->name;
    m->llink = NIL;
    m->clink = NIL;
    m->rlink = NIL;
    m->type = NIL;
    m->line = line_no;
    m->value = 0;
    k->name = n;
    k->llink = b;
    k->rlink = m;
    return a;
}

A_ID *makeIdentifier(char *s)
{
    A_ID *id = malloc(sizeof(A_ID));
    if (!id) { perror("malloc"); exit(EXIT_FAILURE); }
    id->name = s;
    id->kind = ID_NULL;
    id->specifier = S_NULL;
    id->level = current_level;
    id->address = 0;
    id->init = NIL;
    id->type = NIL;
    id->link = NIL;
    id->line = line_no;
    id->value = 0;
    id->prev = current_id;
    current_id = id;
    return id;
}

A_ID *makeDummyIdentifier(void)
{
    A_ID *id = malloc(sizeof(A_ID));
    if (!id) { perror("malloc"); exit(EXIT_FAILURE); }
    id->name = "";
    id->kind = ID_NULL;
    id->specifier = S_NULL;
    id->level = current_level;
    id->address = 0;
    id->init = NIL;
    id->type = NIL;
    id->link = NIL;
    id->line = line_no;
    id->value = 0;
    id->prev = NIL;
    return id;
}

A_TYPE *makeType(T_KIND k)
{
    A_TYPE *t = malloc(sizeof(A_TYPE));
    if (!t) { perror("malloc"); exit(EXIT_FAILURE); }
    t->kind = k;
    t->size = 0;
    t->local_var_size = 0;
    t->element_type = NIL;
    t->field = NIL;
    t->expr = NIL;
    t->check = FALSE;
    t->prt = FALSE;
    t->line = line_no;
    return t;
}

A_SPECIFIER *makeSpecifier(A_TYPE *t, S_KIND s)
{
    A_SPECIFIER *p = malloc(sizeof(A_SPECIFIER));
    if (!p) { perror("malloc"); exit(EXIT_FAILURE); }
    p->type = t;
    p->stor = s;
    p->line = line_no;
    return p;
}


A_ID *searchIdentifier(char *s, A_ID *id)
{
    while (id) {
        if (id->kind != ID_FIELD &&
            strcmp(id->name, s) == 0)
            break;

        id = id->prev;
    }
    return id;
}

A_ID *searchIdentifierAtCurrentLevel(char *s, A_ID *id)
{
    while (id) {
        if (id->level < current_level) return NIL;

        if (id->kind != ID_FIELD &&
            strcmp(id->name, s) == 0)
            break;

        id = id->prev;
    }
    return id;
}

void checkForwardReference(void)
{
    A_ID *id = current_id;
    A_TYPE *t;
    while (id) {
        if (id->level < current_level) break;
        t = id->type;
        if (id->kind == ID_NULL)
            syntax_error_message(31, id->name);
        else if ((id->kind == ID_STRUCT || id->kind == ID_ENUM) &&
                 t && t->field == NIL)
            syntax_error_message(32, id->name);
        id = id->prev;
    }
}

void setDefaultSpecifier(A_SPECIFIER *p)
{
    if (p->type == NIL) p->type = int_type;
    if (p->stor == S_NULL) p->stor = S_AUTO;
}

A_SPECIFIER *updateSpecifier(A_SPECIFIER *p, A_TYPE *t, S_KIND s)
{
    if (t) {
        if (p->type) {
            if (p->type != t) syntax_error_message(24, NIL);
        } else p->type = t;
    }
    if (s) {
        if (p->stor) {
            if (s != p->stor) syntax_error_message(24, NIL);
        } else p->stor = s;
    }
    return p;
}

A_ID *normalizeVoidParameterList(A_ID *id)
{
    A_ID *a;

    if (id == NIL)
        return NIL;

    // 이미 개별 검사에서 오류가 발생한 named void 확인
    a = id;
    while (a) {
        if (a->type == void_type &&
            a->name[0] != '\0')
            return NIL;

        a = a->link;
    }

    // 이름 없는 단독 void는 파라미터 없음
    if (id->link == NIL &&
        id->name[0] == '\0' &&
        id->type == void_type)
        return NIL;

    // 다른 파라미터와 함께 사용된 unnamed void 검사
    a = id;
    while (a) {
        if (a->type == void_type &&
            a->name[0] == '\0' &&
            id->link != NIL) {
            syntax_error_message(14, NIL);
            return NIL;
        }

        a = a->link;
    }

    return id;
}

A_ID *linkDeclaratorList(A_ID *id1, A_ID *id2)
{
    A_ID *m = id1;
    if (id1 == NIL) return id2;
    while (m->link) m = m->link;
    m->link = id2;
    return id1;
}

A_ID *getIdentifierDeclared(char *s)
{
    A_ID *id = searchIdentifier(s, current_id);
    if (id == NIL) syntax_error_message(13, s);
    return id;
}


A_TYPE *getTypeOfStructOrEnumIdentifier(T_KIND k, char *s, ID_KIND kk)
{
    A_TYPE *t;
    A_ID *id = searchIdentifier(s, current_id);
    if (id) {
        if (id->kind == kk && id->type && id->type->kind == k)
            return id->type;
        syntax_error_message(11, s);
    }
    t = makeType(k);
    id = makeIdentifier(s);
    id->kind =kk;
    id->type = t;
    return t;
}

A_ID *setDeclaratorInit(A_ID *id, A_NODE *n)
{
    id->init = n;
    return id;
}

A_ID *setDeclaratorKind(A_ID *id, ID_KIND k)
{
    if (searchIdentifierAtCurrentLevel(id->name, id->prev))
        syntax_error_message(12, id->name);
    id->kind = k;
    return id;
}

A_ID *setDeclaratorType(A_ID *id, A_TYPE *t)
{
    id->type = t;
    return id;
}

A_ID *setDeclaratorElementType(A_ID *id, A_TYPE *t)
{
    A_TYPE *tt;
    if (id->type == NIL) id->type = t;
    else {
        tt = id->type;
        while (tt->element_type) tt = tt->element_type;
        tt->element_type = t;
    }
    return id;
}

A_ID *setDeclaratorTypeAndKind(A_ID *id, A_TYPE *t, ID_KIND k)
{
    id = setDeclaratorElementType(id, t);
    id = setDeclaratorKind(id, k);
    return id;
}

A_ID *setFunctionDeclaratorSpecifier(A_ID *id, A_SPECIFIER *p)
{
    A_ID *a;
    if (p->stor) syntax_error_message(25, NIL);
    setDefaultSpecifier(p);
    if (!id->type || id->type->kind != T_FUNC) {
        syntax_error_message(21, NIL);
        return id;
    }
    id = setDeclaratorElementType(id, p->type);
    id->kind = ID_FUNC;
    a = searchIdentifierAtCurrentLevel(id->name, id->prev);
    if (a) {
        if (a->kind != ID_FUNC || a->type->expr)
            syntax_error_message(12, id->name);
        else {
            if (isNotSameFormalParameters(a->type->field, id->type->field))
                syntax_error_message(22, id->name);
            if (isNotSameType(a->type->element_type, id->type->element_type))
                syntax_error_message(26, a->name);
        }
    }
    current_id = id;
    a = id->type->field;

    while (a) {
        a->level = current_level + 1;
 
        if (strlen(a->name)) {
            a->prev = current_id;
            current_id = a;
        }
        else if (a->type)
            syntax_error_message(23, NIL);
 
        a = a->link;
    }
    return id;
}

A_ID *setFunctionDeclaratorBody(A_ID *id, A_NODE *n)
{
    if (id && id->type && id->type->kind == T_FUNC) {
        id->type->expr = n;
        current_id = id;
    }
    return id;
}

A_ID *setDeclaratorListSpecifier(A_ID *id, A_SPECIFIER *p)
{
    A_ID *a;
    setDefaultSpecifier(p);
    a = id;
    while (a) {
        if (strlen(a->name) && searchIdentifierAtCurrentLevel(a->name, a->prev))
            syntax_error_message(12, a->name);
        a = setDeclaratorElementType(a, p->type);
        if (p->stor == S_TYPEDEF) a->kind = ID_TYPE;
        else if (a->type && a->type->kind == T_FUNC) a->kind = ID_FUNC;
        else a->kind = ID_VAR;
        a->specifier = p->stor;
        if (a->specifier == S_NULL) a->specifier = S_AUTO;
        a = a->link;
    }
    return id;
}


A_ID *setParameterDeclaratorSpecifier(A_ID *id, A_SPECIFIER *p)
{
    if (id->name && id->name[0] != '\0' &&
        searchIdentifierAtCurrentLevel(id->name, id->prev))
        syntax_error_message(12, id->name);

    if (p->stor || (p->type == void_type &&
        (id->name[0] != '\0' || id->type != NIL)))
        syntax_error_message(14, NIL);

    setDefaultSpecifier(p);
    id = setDeclaratorElementType(id, p->type);
    id->kind = ID_PARM;

    return id;
}


A_ID *setStructDeclaratorListSpecifier(A_ID *id, A_TYPE *t)
{
    A_ID *a = id;

    while (a) {
        a = setDeclaratorElementType(a, t);
        a->kind = ID_FIELD;
        a = a->link;
    }

    return id;
}


A_TYPE *setTypeNameSpecifier(A_TYPE *t, A_SPECIFIER *p)
{
    if (p->stor) syntax_error_message(20, NIL);
    setDefaultSpecifier(p);
    return setTypeElementType(t, p->type);
}

A_TYPE *setTypeElementType(A_TYPE *t, A_TYPE *s)
{
    A_TYPE *q;
    if (t == NIL) return s;
    q = t;
    while (q->element_type) q = q->element_type;
    q->element_type = s;
    return t;
}

A_TYPE *setTypeField(A_TYPE *t, A_ID *n)
{
    A_ID *a, *b;

    if (t->kind == T_STRUCT || t->kind == T_UNION) {
        for (a = n; a; a = a->link) {
            if (!a->name || a->name[0] == '\0')
                continue;

            for (b = a->link; b; b = b->link) {
                if (b->name &&
                    strcmp(a->name, b->name) == 0) {
                    syntax_error_message(12, b->name);
                    break;
                }
            }
        }
    }

    t->field = n;
    return t;
}

A_TYPE *setTypeExpr(A_TYPE *t, A_NODE *n)
{
    t->expr = n;
    return t;
}

A_TYPE *setTypeStructOrEnumIdentifier(T_KIND k, char *s, ID_KIND kk)
{
    A_TYPE *t;
    A_ID *id, *a;
    a = searchIdentifierAtCurrentLevel(s, current_id);
    if (a) {
        if (a->kind == kk && a->type && a->type->kind == k) {
            if (a->type->field) syntax_error_message(12, s);
            else return a->type;
        } else syntax_error_message(12, s);
    }
    id = makeIdentifier(s);
    t = makeType(k);
    id->type = t;
    id->kind = kk;
    return t;
}

A_TYPE *setTypeAndKindOfDeclarator(A_TYPE *t, ID_KIND k, A_ID *id)
{
    if (searchIdentifierAtCurrentLevel(id->name, id->prev))
        syntax_error_message(12, id->name);
    id->type = t;
    id->kind = k;
    return t;
}

BOOLEAN isNotSameFormalParameters(A_ID *a, A_ID *b)
{
    if (a == NIL) return FALSE;
    while (a) {
        if (b == NIL || isNotSameType(a->type, b->type)) return TRUE;
        a = a->link;
        b = b->link;
    }
    return b ? TRUE : FALSE;
}

BOOLEAN isPointerOrArrayType(A_TYPE *t)
{
    return t && (t->kind == T_POINTER || t->kind == T_ARRAY);
}

BOOLEAN isNotSameType(A_TYPE *t1, A_TYPE *t2)
{
    if (isPointerOrArrayType(t1) || isPointerOrArrayType(t2)) {
        if (!t1 || !t2 || t1->kind != t2->kind) return TRUE;
        return isNotSameType(t1->element_type, t2->element_type);
    }
    return t1 != t2;
}

static void registerLibraryFunction(
    char *name, A_TYPE *ret_type,
    A_TYPE *param_type, BOOLEAN variadic)
{
    A_TYPE *t;
    A_ID *id, *param, *dummy;

    t = makeType(T_FUNC);
    t->element_type = ret_type;

    param = makeDummyIdentifier();
    param->kind = ID_PARM;
    param->type = param_type;
    param->level = 1;

    if (variadic) {
        dummy = makeDummyIdentifier();
        dummy->kind = ID_PARM;
        dummy->type = NIL;
        dummy->level = 1;
        param->link = dummy;
    }

    t->field = param;

    id = makeIdentifier(name);
    id->kind = ID_FUNC;
    id->type = t;
}

void initialize(void)
{
	    A_TYPE *malloc_ret_type;
    int_type = setTypeAndKindOfDeclarator(makeType(T_ENUM), ID_TYPE, makeIdentifier("int"));
    float_type = setTypeAndKindOfDeclarator(makeType(T_ENUM), ID_TYPE, makeIdentifier("float"));
    char_type = setTypeAndKindOfDeclarator(makeType(T_ENUM), ID_TYPE, makeIdentifier("char"));
    void_type = setTypeAndKindOfDeclarator(makeType(T_VOID), ID_TYPE, makeIdentifier("void"));
    string_type = setTypeElementType(makeType(T_POINTER), char_type);
    int_type->size = 4; int_type->check = TRUE;
    float_type->size = 4; float_type->check = TRUE;
    char_type->size = 1; char_type->check = TRUE;
    void_type->size = 0; void_type->check = TRUE;
    string_type->size = 4; string_type->check = TRUE;
registerLibraryFunction("printf", void_type, string_type, TRUE);
registerLibraryFunction("scanf", void_type, string_type, TRUE);
malloc_ret_type =
    setTypeElementType(makeType(T_POINTER), void_type);

malloc_ret_type->size = 4;
malloc_ret_type->check = TRUE;

registerLibraryFunction("malloc",
    malloc_ret_type, int_type, FALSE);
}


void syntax_error_message(int i, char *s)
{
    syntax_error++;
    printf("line %d: syntax error: ", line_no);
    switch (i) {
    case 11: printf("illegal referencing struct or union identifier %s", s ? s : ""); break;
    case 12: printf("redeclaration of identifier %s", s ? s : ""); break;
    case 13: printf("undefined identifier %s", s ? s : ""); break;
    case 14: printf("illegal type specifier in formal parameter"); break;
    case 20: printf("illegal storage class in type specifiers"); break;
    case 21: printf("illegal function declarator"); break;
    case 22: printf("conflicting parm type in prototype function %s", s ? s : ""); break;
    case 23: printf("empty parameter name"); break;
    case 24: printf("illegal declaration specifiers"); break;
    case 25: printf("illegal function specifiers"); break;
    case 26: printf("illegal or conflicting return type in function %s", s ? s : ""); break;
    case 31: printf("undefined type for identifier %s", s ? s : ""); break;
    case 32: printf("incomplete forward reference for identifier %s", s ? s : ""); break;
    default: printf("unknown"); break;
    }
    if (!yytext || !*yytext) printf(" at end\n");
    else printf(" near %s\n", yytext);
}
A_ID *setTypeOnlyDeclaration(A_SPECIFIER *p)
{
    A_ID *id;

    if (p == NIL || p->type == NIL) {
        syntax_error_message(24, NIL);
        return NIL;
    }

    if (p->stor != S_NULL) {
        syntax_error_message(20, NIL);
        return NIL;
    }

    if (p->type->kind != T_STRUCT &&
        p->type->kind != T_UNION) {
        syntax_error_message(24, NIL);
        return NIL;
    }

    id = makeDummyIdentifier();
    id->type = p->type;
    id->kind = ID_TYPE;

    return id;
}

