#include "lily_conexpr.h"
#include "lily_emitter.h"
#include "lily_token.h"

#define SET_DOUBLE(val) \
{ \
    cval->cls_id = LILY_ID_DOUBLE; \
    cval->doubleval = val; \
}

#define SET_FIELD(cid, field, val) \
{ \
    cval->cls_id = cid; \
    cval->field = val; \
}

#define SET_INTEGER(val) \
{ \
    cval->cls_id = LILY_ID_INTEGER; \
    cval->integer = val; \
}

static const char *name_for_val_cid(lily_conexpr_value *v)
{
    static const char *names[] = {
        "",
        "Integer",
        "Double",
        "String",
        "Byte",
        "ByteString",
        "Boolean",
    };

    return names[v->cls_id];
}

static void error_conexpr_binop_types(lily_emit_state *emit, lily_ast *ast,
        lily_conexpr_value *left, lily_conexpr_value *right)
{

    lily_raise_tree(emit->raiser, ast, "Invalid operation: %s %s %s.",
            name_for_val_cid(left), tokname(ast->op), name_for_val_cid(right));
}

static void error_conexpr_zero_div(lily_emit_state *emit, lily_ast *ast)
{
    lily_raise_tree(emit->raiser, ast, "Attempt to divide by zero.");
}

static void exec_conexpr_literal(lily_emit_state *emit, lily_ast *ast,
        lily_conexpr_value *cval)
{
    lily_value *lit_val = lily_literal_at(emit->symtab, ast->literal_reg_spot);

    switch (ast->type->cls_id) {
        case LILY_ID_INTEGER:
            SET_INTEGER(lit_val->value.integer)
            break;
        case LILY_ID_DOUBLE:
            SET_DOUBLE(lit_val->value.doubleval)
            break;
        case LILY_ID_BYTESTRING:
        case LILY_ID_STRING:
            SET_FIELD(ast->type->cls_id, text, (lily_literal *)lit_val)
            break;
        default:
            /* Byte and Boolean have specialized trees. This is `unit`. */
            lily_raise_tree(emit->raiser, ast,
                    "Expected a valid constant value here.");
    }
}

static int conexpr_verify_promote(lily_conexpr_value *left,
        lily_conexpr_value *right)
{
    uint16_t rhs_cid = right->cls_id;
    int ok = 0;

    /* This should sync with emitter's arith_group_for. */
    if (left->cls_id == LILY_ID_INTEGER) {
        if (rhs_cid == LILY_ID_INTEGER || rhs_cid == LILY_ID_BYTE)
            ok = 1;
        else if (rhs_cid == LILY_ID_DOUBLE) {
            int64_t temp = left->integer;

            left->doubleval = (double)temp;
            left->cls_id = LILY_ID_DOUBLE;
            ok = 1;
        }
    }
    else if (left->cls_id == LILY_ID_DOUBLE) {
        if (rhs_cid == LILY_ID_DOUBLE)
            ok = 1;
        else if (rhs_cid == LILY_ID_INTEGER) {
            int64_t temp = right->integer;

            right->doubleval = (double)temp;
            right->cls_id = LILY_ID_DOUBLE;
            ok = 1;
        }
    }
    else if (left->cls_id == LILY_ID_BYTE) {
        if (rhs_cid == LILY_ID_BYTE || rhs_cid == LILY_ID_INTEGER)
            ok = 1;
    }

    return ok;
}

static void exec_conexpr_unary(lily_emit_state *emit, lily_ast *ast,
        lily_conexpr_value *cval)
{
    lily_conexpr_value left;

    cval->cls_id = LILY_ID_UNSET;
    lily_exec_conexpr(emit, ast->left, &left);

    uint16_t lhs_id = left.cls_id;

    /* This should sync with emitter's eval_unary_op. */
    if (ast->op == tk_not) {
        if (lhs_id == LILY_ID_BOOLEAN ||
            lhs_id == LILY_ID_INTEGER) {
            SET_FIELD(lhs_id, integer, !left.integer)
        }
    }
    else if (ast->op == tk_tilde) {
        if (lhs_id == LILY_ID_INTEGER)
            SET_FIELD(lhs_id, integer, ~left.integer)
    }
    else if (ast->op == tk_minus) {
        if (lhs_id == LILY_ID_INTEGER)
            SET_INTEGER(-left.integer)
        else if (lhs_id == LILY_ID_DOUBLE)
            SET_DOUBLE(-left.doubleval)
    }

    if (cval->cls_id == LILY_ID_UNSET)
        lily_raise_tree(emit->raiser, ast, "Invalid operation: %s%s.",
                tokname(ast->op), name_for_val_cid(&left));
}

#define NUMBER_OP(op_token, OP) \
case op_token: \
if (left.cls_id != LILY_ID_DOUBLE) \
    SET_INTEGER(left.integer OP right.integer) \
else \
    SET_DOUBLE(left.doubleval OP right.doubleval) \
break;

#define INTEGER_OP(op_token, OP) \
case op_token: \
    SET_INTEGER(left.integer OP right.integer) \
break;

#define SAFE_NUMBER_OP(op_token, OP) \
case op_token: \
if (left.cls_id != LILY_ID_DOUBLE) { \
    if (right.integer == 0) \
        error_conexpr_zero_div(emit, ast); \
    SET_INTEGER(left.integer OP right.integer) \
} \
else { \
    if (right.integer == 0) \
        error_conexpr_zero_div(emit, ast); \
    SET_DOUBLE(left.doubleval OP right.doubleval) \
} \
break;

#define SAFE_INTEGER_OP(op_token, OP) \
case op_token: \
if (left.cls_id != LILY_ID_DOUBLE) { \
    if (right.integer == 0) \
        error_conexpr_zero_div(emit, ast); \
    SET_INTEGER(left.integer OP right.integer) \
} \
break;

void lily_exec_conexpr(lily_emit_state *emit, lily_ast *ast,
        lily_conexpr_value *cval)
{
    if (ast->tree_type == tree_integer)
        SET_INTEGER(ast->backing_value)
    else if (ast->tree_type == tree_binary) {
        lily_conexpr_value left, right;

        lily_exec_conexpr(emit, ast->left, &left);
        lily_exec_conexpr(emit, ast->right, &right);

        if (conexpr_verify_promote(&left, &right) == 0)
            error_conexpr_binop_types(emit, ast, &left, &right);

        switch (ast->op) {
            NUMBER_OP(tk_plus, +)
            NUMBER_OP(tk_minus, -)
            SAFE_NUMBER_OP(tk_divide, /)
            SAFE_INTEGER_OP(tk_modulo, %)
            NUMBER_OP(tk_multiply, *)
            INTEGER_OP(tk_bitwise_and, &)
            INTEGER_OP(tk_bitwise_xor, ^)
            INTEGER_OP(tk_left_shift, <<)
            INTEGER_OP(tk_right_shift, >>)
            default:
                SET_INTEGER(left.integer | right.integer);
                break;
        }
    }
    else if (ast->tree_type == tree_literal)
        exec_conexpr_literal(emit, ast, cval);
    else if (ast->tree_type == tree_parenth)
        lily_exec_conexpr(emit, ast->arg_start, cval);
    else if (ast->tree_type == tree_unary)
        exec_conexpr_unary(emit, ast, cval);
    else if (ast->tree_type == tree_self)
        lily_raise_tree(emit->raiser, ast,
                "Expected a valid constant value here.");
    else if (ast->tree_type == tree_byte)
        SET_FIELD(LILY_ID_BYTE, integer, ast->backing_value)
    else
        /* Should be a boolean value, but also handles unhandled values. */
        SET_FIELD(LILY_ID_BOOLEAN, integer, ast->backing_value)
}
