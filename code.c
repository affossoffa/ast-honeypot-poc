#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "type.h"

typedef enum op {
    OP_NULL,
    LOD, LDX, LDXB, LDA, LITI,
    STO, STOB, STX, STXB,
    SUBI, SUBF, DIVI, DIVF,
    ADDI, ADDF, OFFSET, MULI, MULF, MOD,
    LSSI, LSSF, GTRI, GTRF,
    LEQI, LEQF, GEQI, GEQF,
    NEQI, NEQF, EQLI, EQLF,
    NOT, OR, AND, CVTI, CVTF,
    JPC, JPCR, JMP, JPT, JPTR,
    INT, INCI, INCF, DECI, DECF,
    SUP, CAL, ADDR, RET,
    MINUSI, MINUSF, LDI, LDIB, POP
} OPCODE;

static const char *opcode_name[] = {
    "OP_NULL",
    "LOD", "LDX", "LDXB", "LDA", "LITI",
    "STO", "STOB", "STX", "STXB",
    "SUBI", "SUBF", "DIVI", "DIVF",
    "ADDI", "ADDF", "OFFSET", "MULI", "MULF", "MOD",
    "LSSI", "LSSF", "GTRI", "GTRF",
    "LEQI", "LEQF", "GEQI", "GEQF",
    "NEQI", "NEQF", "EQLI", "EQLF",
    "NOT", "OR", "AND", "CVTI", "CVTF",
    "JPC", "JPCR", "JMP", "JPT", "JPTR",
    "INT", "INCI", "INCF", "DECI", "DECF",
    "SUP", "CAL", "ADDR", "RET",
    "MINUSI", "MINUSF", "LDI", "LDIB", "POP"
};

/* Code generation functions */

void code_generation(A_NODE *);
void gen_program(A_NODE *);
void gen_literal_table(void);

void gen_declaration_list(A_ID *);
void gen_declaration(A_ID *);

void gen_expression(A_NODE *);
void gen_expression_left(A_NODE *);
void gen_arg_expression(A_NODE *);


void gen_statement(A_NODE *, int, int);
void gen_statement_list(A_NODE *, int, int);

void gen_initializer_global(A_NODE *, A_TYPE *, int);
void gen_initializer_local(A_NODE *, A_TYPE *, int);

/* Instruction and label functions */

void gen_code_i(OPCODE, int, int);
void gen_code_s(OPCODE, int, char *);
void gen_code_l(OPCODE, int, int);

void gen_label(int, char *);
void gen_label_number(int);

int get_label(void);
void gen_error(int, int);

/* Semantic analysis functions */

extern BOOLEAN isIntType(A_TYPE *);
extern BOOLEAN isFloatType(A_TYPE *);
extern BOOLEAN isPointerType(A_TYPE *);
extern BOOLEAN isArrayType(A_TYPE *);
extern BOOLEAN isPointerOrArrayType(A_TYPE *);
extern BOOLEAN isStructOrUnionType(A_TYPE *);
extern BOOLEAN isFunctionType(A_TYPE *);
extern BOOLEAN isVoidType(A_TYPE *);
extern BOOLEAN isIntegralType(A_TYPE *);

/* External variables */

extern A_TYPE *int_type;
extern A_TYPE *float_type;
extern A_TYPE *char_type;
extern A_TYPE *void_type;
extern A_TYPE *string_type;

extern A_LITERAL literal_table[];
extern int literal_no;

/* Code generation variables */

extern FILE *fout;

int gen_err = 0;
static int label_no = 0;

/* Instruction generation */

void gen_code_i(OPCODE op, int l, int a)
{
    fprintf(fout, "\t%s\t%d,%d\n",
            opcode_name[op], l, a);
}

void gen_code_s(OPCODE op, int l, char *s)
{
    fprintf(fout, "\t%s\t%d,%s\n",
            opcode_name[op], l, s);
}

void gen_code_l(OPCODE op, int l, int label)
{
    fprintf(fout, "\t%s\t%d,L%d\n",
            opcode_name[op], l, label);
}

/* Label generation */

void gen_label(int l, char *s)
{
    (void)l;
    fprintf(fout, "%s:\n", s);
}

void gen_label_number(int label)
{
    fprintf(fout, "L%d:\n", label);
}

int get_label(void)
{
    return ++label_no;
}

/* Program generation */

void code_generation(A_NODE *node)
{
    gen_program(node);
    gen_literal_table();
}


void gen_program(A_NODE *node)
{
    A_ID *id;

    switch (node->name) {

    case N_PROGRAM:

        gen_code_i(INT, 0, node->value);

        /* Initialize global variables */

        id = (A_ID *)node->clink;

        while (id) {

            if (id->kind == ID_VAR &&
                id->level == 0 &&
                id->init) {

                gen_initializer_global(
                    id->init,
                    id->type,
                    id->address);
            }

            id = id->link;
        }

/* Reserve main return value space */

gen_code_i(INT, 0, 4);

gen_code_s(SUP, 0, "main");
gen_code_i(RET, 0, 0);
        gen_declaration_list(
            (A_ID *)node->clink);

        break;

    default:
        gen_error(100, node->line);
        break;
    }
}

/* Literal table generation */

void gen_literal_table(void)
{
    int i;

    for (i = 1; i <= literal_no; i++) {

        fprintf(fout, ".literal %5d ",
                literal_table[i].addr);

        if (literal_table[i].type == int_type)
            fprintf(fout, "%d\n",
                    literal_table[i].value.i);

        else if (literal_table[i].type == float_type)
            fprintf(fout, "%f\n",
                    literal_table[i].value.f);

        else if (literal_table[i].type == char_type)
            fprintf(fout, "%d\n",
                    literal_table[i].value.c);

        else if (literal_table[i].type == string_type)
            fprintf(fout, "%s\n",
                    literal_table[i].value.s);
    }
}

/* Code generation error */

void gen_error(int i, int line)
{
    gen_err++;

    fprintf(stderr, "code generation error at line %d: ",
            line);

    switch (i) {

    case 11:
        fprintf(stderr, "illegal identifier in expression");
        break;

    case 12:
        fprintf(stderr, "illegal l-value expression");
        break;

    case 13:
        fprintf(stderr, "identifier is not an l-value");
        break;

    case 20:
        fprintf(stderr, "illegal default label");
        break;

    case 21:
        fprintf(stderr, "illegal case label");
        break;

    case 22:
        fprintf(stderr, "no destination for continue");
        break;

    case 23:
        fprintf(stderr, "no destination for break");
        break;

    case 100:
        fprintf(stderr, "fatal compiler error");
        break;

    default:
        fprintf(stderr, "unknown error");
        break;
    }

    fprintf(stderr, "\n");
}

/* Declaration generation */

void gen_declaration_list(A_ID *id)
{
    while (id) {
        gen_declaration(id);
        id = id->link;
    }
}

void gen_declaration(A_ID *id)
{
    switch (id->kind) {

case ID_VAR:

    if (id->init && id->level != 0) {

        gen_initializer_local(
            id->init,
            id->type,
            id->address);
    }

    break;
    case ID_FUNC:
        if (id->type->expr) {
            gen_label(0, id->name);

            gen_code_i(INT, 0,
                       id->type->local_var_size);

            gen_statement(id->type->expr, 0, 0);

            gen_code_i(RET, 0, 0);
        }
        break;

    case ID_PARM:
    case ID_TYPE:
    case ID_ENUM:
    case ID_STRUCT:
    case ID_FIELD:
    case ID_ENUM_LITERAL:
    case ID_NULL:
        break;

    default:
        gen_error(100, id->line);
        break;
    }
}

/* Scalar initializer generation */

static void gen_initializer_scalar(
    A_NODE *node, A_TYPE *t,
    int addr, int level)
{
    A_NODE *expr;

    if (!node)
        return;

    if (node->name != N_INIT_LIST_ONE) {
        gen_error(100, node->line);
        return;
    }

    if (t->kind != T_ENUM &&
        t->kind != T_POINTER) {

        gen_error(100, node->line);
        return;
    }

    if (t->size != 1 && t->size != 4) {
        gen_error(100, node->line);
        return;
    }

    expr = node->clink;

    if (!expr || !expr->type) {
        gen_error(100, node->line);
        return;
    }

    /* Generate destination address */

    gen_code_i(LDA, level, addr);

    /* Generate initializer value */

    gen_expression(expr);

    /* Arithmetic type conversion */

    if (t == float_type &&
        expr->type != float_type) {

        gen_code_i(CVTF, 0, 0);
    }

    else if (t != float_type &&
             expr->type == float_type) {

        gen_code_i(CVTI, 0, 0);
    }

    /* Store initializer value */

    if (t->size == 1)
        gen_code_i(STOB, 0, 0);
    else
        gen_code_i(STO, 0, 0);
}

/* Zero initializer generation */

static void gen_initializer_zero(
    A_TYPE *t, int addr, int level)
{
    A_ID *field;
    int i, count;

    if (t->kind == T_ARRAY) {

        count = (int)(intptr_t)t->expr;

        for (i = 0; i < count; i++) {

            gen_initializer_zero(
                t->element_type,
                addr + i * t->element_type->size,
                level);
        }
    }

    else if (t->kind == T_STRUCT) {

        field = t->field;

        while (field) {

            gen_initializer_zero(
                field->type,
                addr + field->address,
                level);

            field = field->link;
        }
    }

    else if (t->kind == T_ENUM ||
             t->kind == T_POINTER) {

        gen_code_i(LDA, level, addr);
        gen_code_i(LITI, 0, 0);

        if (t == float_type)
            gen_code_i(CVTF, 0, 0);

        if (t->size == 1)
            gen_code_i(STOB, 0, 0);
        else
            gen_code_i(STO, 0, 0);
    }

    else {
        gen_error(100, t->line);
    }
}


/* Recursive initializer generation */

static void gen_initializer(
    A_NODE *node, A_TYPE *t,
    int addr, int level)
{
    A_NODE *list;
    A_ID *field;
    int i, count;

    if (!node ||
        node->name == N_INIT_LIST_NIL) {

        gen_initializer_zero(t, addr, level);
        return;
    }

    switch (t->kind) {

    case T_ARRAY:

        if (node->name != N_INIT_LIST) {
            gen_error(100, node->line);
            return;
        }

        count = (int)(intptr_t)t->expr;
        list = node;

        for (i = 0; i < count; i++) {

            if (list &&
                list->name == N_INIT_LIST) {

                gen_initializer(
                    list->llink,
                    t->element_type,
                    addr + i * t->element_type->size,
                    level);

                list = list->rlink;
            }

            else {

                gen_initializer_zero(
                    t->element_type,
                    addr + i * t->element_type->size,
                    level);
            }
        }

        if (list &&
            list->name != N_INIT_LIST_NIL) {

            gen_error(100, node->line);
        }

        break;

    case T_STRUCT:

        if (node->name != N_INIT_LIST) {
            gen_error(100, node->line);
            return;
        }

        field = t->field;
        list = node;

        while (field) {

            if (list &&
                list->name == N_INIT_LIST) {

                gen_initializer(
                    list->llink,
                    field->type,
                    addr + field->address,
                    level);

                list = list->rlink;
            }

            else {

                gen_initializer_zero(
                    field->type,
                    addr + field->address,
                    level);
            }

            field = field->link;
        }

        if (list &&
            list->name != N_INIT_LIST_NIL) {

            gen_error(100, node->line);
        }

        break;

    case T_ENUM:
    case T_POINTER:

        gen_initializer_scalar(
            node, t, addr, level);

        break;

    default:

        gen_error(100, node->line);
        break;
    }
}

void gen_initializer_global(
    A_NODE *node, A_TYPE *t, int addr)
{
    gen_initializer(
        node, t, addr, 0);
}

void gen_initializer_local(
    A_NODE *node, A_TYPE *t, int addr)
{
    gen_initializer(
        node, t, addr, 1);
}

/* Expression generation */

void gen_expression(A_NODE *node)
{
    A_ID *id;
    A_TYPE *t;
    int i;

    switch (node->name) {

    case N_EXP_IDENT:
        id = (A_ID *)node->clink;
        t = id->type;

        switch (id->kind) {

        case ID_VAR:
        case ID_PARM:

            switch (t->kind) {

case T_ENUM:
case T_POINTER:
    if (t->size == 1) {
        gen_expression_left(node);
        gen_code_i(LDIB, 0, 0);
    }
    else {
        gen_code_i(LOD,
            id->level == 0 ? 0 : 1,
            id->address);
    }
    break;
            case T_ARRAY:
                if (id->kind == ID_VAR)
                    gen_code_i(LDA,
                        id->level == 0 ? 0 : 1,
                        id->address);
                else
                    gen_code_i(LOD, 1, id->address);
                break;

            default:
                gen_error(11, node->line);
                break;
            }
            break;

        case ID_ENUM_LITERAL:
            gen_code_i(LITI, 0, id->value);
            break;

        case ID_FUNC:
            gen_code_s(ADDR, 0, id->name);
            break;

        default:
            gen_error(11, node->line);
            break;
        }
        break;

    case N_EXP_INT_CONST:
        gen_code_i(LITI, 0,
                   (int)(intptr_t)node->clink);
        break;

    case N_EXP_FLOAT_CONST:
        i = (int)(intptr_t)node->clink;
        gen_code_i(LOD, 0, literal_table[i].addr);
        break;

    case N_EXP_CHAR_CONST:
        gen_code_i(LITI, 0,
                   (int)(intptr_t)node->clink);
        break;

    case N_EXP_STRING_LITERAL:
        i = (int)(intptr_t)node->clink;
        gen_code_i(LDA, 0, literal_table[i].addr);
        break;

    case N_EXP_MUL:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->type == float_type)
            gen_code_i(MULF, 0, 0);
        else
            gen_code_i(MULI, 0, 0);
        break;

    case N_EXP_DIV:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->type == float_type)
            gen_code_i(DIVF, 0, 0);
        else
            gen_code_i(DIVI, 0, 0);
        break;

    case N_EXP_MOD:
        gen_expression(node->llink);
        gen_expression(node->rlink);
        gen_code_i(MOD, 0, 0);
        break;

    case N_EXP_ADD:

        if (node->llink->type->kind == T_POINTER) {
            gen_expression(node->llink);
            gen_expression(node->rlink);

            gen_code_i(LITI, 0,
                node->llink->type->element_type->size);

            gen_code_i(MULI, 0, 0);
            gen_code_i(ADDI, 0, 0);
        }

        else if (node->rlink->type->kind == T_POINTER) {
            gen_expression(node->llink);

            gen_code_i(LITI, 0,
                node->rlink->type->element_type->size);

            gen_code_i(MULI, 0, 0);

            gen_expression(node->rlink);
            gen_code_i(ADDI, 0, 0);
        }

        else {
            gen_expression(node->llink);
            gen_expression(node->rlink);

            if (node->type == float_type)
                gen_code_i(ADDF, 0, 0);
            else
                gen_code_i(ADDI, 0, 0);
        }
        break;

    case N_EXP_SUB:

        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type->kind == T_POINTER &&
            node->rlink->type->kind == T_POINTER) {

            gen_code_i(SUBI, 0, 0);

            gen_code_i(LITI, 0,
                node->llink->type->element_type->size);

            gen_code_i(DIVI, 0, 0);
        }

        else if (node->llink->type->kind == T_POINTER) {

            gen_code_i(LITI, 0,
                node->llink->type->element_type->size);

            gen_code_i(MULI, 0, 0);
            gen_code_i(SUBI, 0, 0);
        }

        else {
            if (node->type == float_type)
                gen_code_i(SUBF, 0, 0);
            else
                gen_code_i(SUBI, 0, 0);
        }
        break;
    case N_EXP_PLUS:
        gen_expression(node->clink);
        break;

    case N_EXP_MINUS:
        gen_expression(node->clink);

        if (node->type == float_type)
            gen_code_i(MINUSF, 0, 0);
        else
            gen_code_i(MINUSI, 0, 0);
        break;

    case N_EXP_NOT:
        gen_expression(node->clink);
        gen_code_i(NOT, 0, 0);
        break;

    case N_EXP_SIZE_EXP:
    case N_EXP_SIZE_TYPE:
        gen_code_i(LITI, 0,
                   (int)(intptr_t)node->clink);
        break;

    case N_EXP_CAST:
        gen_expression(node->rlink);

        if (node->type != node->rlink->type) {
            if (node->type == float_type)
                gen_code_i(CVTF, 0, 0);
            else if (node->rlink->type == float_type)
                gen_code_i(CVTI, 0, 0);
        }
        break;

    case N_EXP_LSS:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(LSSF, 0, 0);
        else
            gen_code_i(LSSI, 0, 0);
        break;

    case N_EXP_GTR:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(GTRF, 0, 0);
        else
            gen_code_i(GTRI, 0, 0);
        break;

    case N_EXP_LEQ:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(LEQF, 0, 0);
        else
            gen_code_i(LEQI, 0, 0);
        break;

    case N_EXP_GEQ:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(GEQF, 0, 0);
        else
            gen_code_i(GEQI, 0, 0);
        break;

    case N_EXP_EQL:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(EQLF, 0, 0);
        else
            gen_code_i(EQLI, 0, 0);
        break;

    case N_EXP_NEQ:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->llink->type == float_type)
            gen_code_i(NEQF, 0, 0);
        else
            gen_code_i(NEQI, 0, 0);
        break;

    case N_EXP_AND:
        gen_expression(node->llink);
        gen_code_l(JPCR, 0, i = get_label());
        gen_expression(node->rlink);
        gen_label_number(i);

        gen_code_i(NOT, 0, 0);
        gen_code_i(NOT, 0, 0);
        break;

    case N_EXP_OR:
        gen_expression(node->llink);
        gen_code_l(JPTR, 0, i = get_label());
        gen_expression(node->rlink);
        gen_label_number(i);

        gen_code_i(NOT, 0, 0);
        gen_code_i(NOT, 0, 0);
        break;
    case N_EXP_ASSIGN:
        if (node->type->size != 1 &&
            node->type->size != 4) {
            gen_error(100, node->line);
            break;
        }

        gen_expression_left(node->llink);
        gen_expression(node->rlink);

        if (node->type->size == 1)
            gen_code_i(STXB, 0, 0);
        else
            gen_code_i(STX, 0, 0);
        break;

    case N_EXP_AMP:
        gen_expression_left(node->clink);
        break;

    case N_EXP_ARRAY:
    case N_EXP_STRUCT:
    case N_EXP_ARROW:
    case N_EXP_STAR:

        gen_expression_left(node);

        if (node->type->kind == T_ARRAY ||
            node->type->kind == T_FUNC)
            break;

        if (node->type->size == 1)
            gen_code_i(LDIB, 0, 0);
        else if (node->type->size == 4)
            gen_code_i(LDI, 0, 0);
        else
            gen_error(100, node->line);
        break;
    case N_EXP_POST_INC:
    case N_EXP_POST_DEC:
    case N_EXP_PRE_INC:
    case N_EXP_PRE_DEC:

        t = node->clink->type;

        /* Preserve the original value for postfix */
        if (node->name == N_EXP_POST_INC ||
            node->name == N_EXP_POST_DEC)
            gen_expression(node->clink);

        gen_expression_left(node->clink);

        if (t->size == 1)
            gen_code_i(LDXB, 0, 0);
        else
            gen_code_i(LDX, 0, 0);

        /* Pointer increment and decrement */
        if (t->kind == T_POINTER) {
            gen_code_i(LITI, 0,
                       t->element_type->size);

            if (node->name == N_EXP_POST_INC ||
                node->name == N_EXP_PRE_INC)
                gen_code_i(ADDI, 0, 0);
            else
                gen_code_i(SUBI, 0, 0);
        }

        /* Floating-point increment and decrement */
        else if (t == float_type) {
            if (node->name == N_EXP_POST_INC ||
                node->name == N_EXP_PRE_INC)
                gen_code_i(INCF, 0, 0);
            else
                gen_code_i(DECF, 0, 0);
        }

        /* Integer increment and decrement */
        else {
            if (node->name == N_EXP_POST_INC ||
                node->name == N_EXP_PRE_INC)
                gen_code_i(INCI, 0, 0);
            else
                gen_code_i(DECI, 0, 0);
        }

        /* Store the updated value */
        if (node->name == N_EXP_POST_INC ||
            node->name == N_EXP_POST_DEC) {

            if (t->size == 1)
                gen_code_i(STOB, 0, 0);
            else
                gen_code_i(STO, 0, 0);
        }
        else {
            if (t->size == 1)
                gen_code_i(STXB, 0, 0);
            else
                gen_code_i(STX, 0, 0);
        }
        break;
    case N_EXP_FUNCTION_CALL:
        t = node->llink->type;

        i = t->element_type->element_type->size;

        if (i % 4)
            i = i / 4 * 4 + 4;

        if (node->rlink &&
            node->rlink->name != N_ARG_LIST_NIL) {

            gen_code_i(INT, 0, 12 + i);

            gen_arg_expression(node->rlink);

            gen_code_i(POP, 0,
                       node->rlink->value / 4 + 3);
        }
        else {
            gen_code_i(INT, 0, i);
        }

        gen_expression(node->llink);

        gen_code_i(CAL, 0, 0);
        break;
    default:
        gen_error(100, node->line);
        break;
    }
}

/* Address generation */

void gen_expression_left(A_NODE *node)
{
    A_ID *id;
    int level;

    switch (node->name) {

    case N_EXP_IDENT:
        id = (A_ID *)node->clink;
        level = id->level == 0 ? 0 : 1;

        switch (id->kind) {

        case ID_VAR:
            gen_code_i(LDA, level, id->address);
            break;

        case ID_PARM:
            if (id->type->kind == T_ARRAY)
                gen_code_i(LOD, level, id->address);
            else
                gen_code_i(LDA, level, id->address);
            break;

        case ID_FUNC:
            gen_code_s(ADDR, 0, id->name);
            break;

        default:
            gen_error(13, node->line);
            break;
        }
        break;

    case N_EXP_ARRAY:
        gen_expression(node->llink);
        gen_expression(node->rlink);

        if (node->type->size > 1) {
            gen_code_i(LITI, 0, node->type->size);
            gen_code_i(MULI, 0, 0);
        }

        gen_code_i(OFFSET, 0, 0);
        break;

    case N_EXP_STRUCT:
        gen_expression_left(node->llink);
        id = (A_ID *)node->rlink;

        gen_code_i(LITI, 0, id->address);
        gen_code_i(OFFSET, 0, 0);
        break;

    case N_EXP_ARROW:
        gen_expression(node->llink);
        id = (A_ID *)node->rlink;

        gen_code_i(LITI, 0, id->address);
        gen_code_i(OFFSET, 0, 0);
        break;

    case N_EXP_STAR:
        gen_expression(node->clink);
        break;

    default:
        gen_error(12, node->line);
        break;
    }
}

/* Argument expression generation */

void gen_arg_expression(A_NODE *node)
{
    if (!node)
        return;

    switch (node->name) {

    case N_ARG_LIST:
        gen_expression(node->llink);
        gen_arg_expression(node->rlink);
        break;

    case N_ARG_LIST_NIL:
        break;

    default:
        gen_error(100, node->line);
        break;
    }
}
/* Statement generation */

void gen_statement(A_NODE *node,
                   int cont_label, int break_label)
{
    int l1, l2, l3, i;

    if (!node)
        return;

    switch (node->name) {

    case N_STMT_COMPOUND:
        if (node->llink)
            gen_declaration_list(
                (A_ID *)node->llink);

        gen_statement_list(
            node->rlink,
            cont_label, break_label);
        break;

    case N_STMT_EMPTY:
        break;

    case N_STMT_EXPRESSION:
        gen_expression(node->clink);

        i = node->clink->type->size;

        if (i % 4)
            i = i / 4 * 4 + 4;

        if (i > 0)
            gen_code_i(POP, 0, i / 4);

        break;

    case N_STMT_IF:
        l1 = get_label();

        gen_expression(node->llink);
        gen_code_l(JPC, 0, l1);

        gen_statement(
            node->rlink,
            cont_label, break_label);

        gen_label_number(l1);
        break;

    case N_STMT_IF_ELSE:
        l1 = get_label();
        l2 = get_label();

        gen_expression(node->llink);
        gen_code_l(JPC, 0, l1);

        gen_statement(
            node->clink,
            cont_label, break_label);

        gen_code_l(JMP, 0, l2);

        gen_label_number(l1);

        gen_statement(
            node->rlink,
            cont_label, break_label);

        gen_label_number(l2);
        break;
    case N_STMT_WHILE:

        l1 = get_label();
        l2 = get_label();
        l3 = get_label();

        gen_label_number(l1);

        gen_expression(node->llink);
        gen_code_l(JPC, 0, l2);

        gen_statement(node->rlink, l3, l2);

        gen_label_number(l3);
        gen_code_l(JMP, 0, l1);

        gen_label_number(l2);
        break;

    case N_STMT_DO:

        l1 = get_label();
        l2 = get_label();
        l3 = get_label();

        gen_label_number(l1);

        gen_statement(node->llink, l2, l3);

        gen_label_number(l2);

        gen_expression(node->rlink);
        gen_code_l(JPT, 0, l1);

        gen_label_number(l3);
        break;

    case N_STMT_FOR:

        l1 = get_label();
        l2 = get_label();
        l3 = get_label();

        /* Initialization */

        if (node->llink->llink) {
            gen_expression(node->llink->llink);

            i = node->llink->llink->type->size;

            if (i > 0)
                gen_code_i(POP, 0, (i + 3) / 4);
        }

        /* Condition */

        gen_label_number(l1);

        if (node->llink->clink) {
            gen_expression(node->llink->clink);
            gen_code_l(JPC, 0, l2);
        }

        /* Loop body */

        gen_statement(node->rlink, l3, l2);

        /* Increment */

        gen_label_number(l3);

        if (node->llink->rlink) {
            gen_expression(node->llink->rlink);

            i = node->llink->rlink->type->size;

            if (i > 0)
                gen_code_i(POP, 0, (i + 3) / 4);
        }

        gen_code_l(JMP, 0, l1);

        gen_label_number(l2);
        break;
    case N_STMT_CONTINUE:

        if (cont_label)
            gen_code_l(JMP, 0, cont_label);
        else
            gen_error(22, node->line);

        break;

    case N_STMT_BREAK:

        if (break_label)
            gen_code_l(JMP, 0, break_label);
        else
            gen_error(23, node->line);

        break;
    case N_STMT_RETURN:

        if (node->clink) {

            i = node->clink->type->size;

            if (i % 4)
                i = i / 4 * 4 + 4;

            if (i == 4) {

                gen_code_i(LDA, 1, -i);

                gen_expression(node->clink);

                gen_code_i(STO, 0, 0);
            }
            else if (i == 0) {
                gen_expression(node->clink);
            }
            else {
                gen_error(100, node->line);
            }
        }

        gen_code_i(RET, 0, 0);

        break;
    default:
        gen_error(100, node->line);
        break;
    }
}

/* Statement list generation */

void gen_statement_list(A_NODE *node,
                        int cont_label,
                        int break_label)
{
    if (!node)
        return;

    switch (node->name) {

    case N_STMT_LIST:
        gen_statement(
            node->llink,
            cont_label, break_label);

        gen_statement_list(
            node->rlink,
            cont_label, break_label);
        break;

    case N_STMT_LIST_NIL:
        break;

    default:
        gen_error(100, node->line);
        break;
    }
}
