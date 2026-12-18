#ifndef LILY_CONEXPR_H
# define LILY_CONEXPR_H

# include <stdint.h>

struct lily_ast_;
struct lily_emit_state_;
struct lily_literal_;

typedef struct {
    uint16_t cls_id;
    uint16_t pad1;
    uint32_t pad2;
    union {
        int64_t integer;
        double doubleval;

        /* For ByteString and String. */
        struct lily_literal_ *text;
    };
} lily_conexpr_value;

void lily_exec_conexpr(struct lily_emit_state_ *, struct lily_ast_ *,
        lily_conexpr_value *);

#endif
