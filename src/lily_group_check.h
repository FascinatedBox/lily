#ifndef LILY_GROUP_CHECK_H

/* For reference, relevant predefined class ids are: (from lily.h)
    Unset:      0
    Integer:    1
    Double:     2
    String:     3
    Byte:       4
    ByteString: 5
    Boolean:    6
    Function:   7

    The unset id is for vm use only (for implementing optargs). */

#define G_IS_VALID_CONSTANT_CLS_ID(cls_id) \
    (cls_id < LILY_ID_FUNCTION)

#endif
