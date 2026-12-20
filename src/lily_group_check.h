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
    List        8

    The unset id is for vm use only (for implementing optargs). */

#define G_IS_VALID_CONSTANT_CLS_ID(cls_id) \
    (cls_id < LILY_ID_FUNCTION)

/* Parser allows Hash to have generics for keys to allow Hash methods. */
#define G_IS_VALID_PARSER_HASH_KEY_CLS(cls) \
    (cls->id == LILY_ID_BOOLEAN || \
     cls->id == LILY_ID_STRING || \
     (cls->flags & CLS_IS_BASIC_NUMBER) || \
     cls->id == LILY_ID_GENERIC)

/* Emitter has to block generic keys when building a Hash literal, because the
   generic may resolve to an invalid key type. */
#define G_IS_VALID_HASH_LITERAL_KEY_CLS(cls) \
    (cls->id == LILY_ID_BOOLEAN || \
     cls->id == LILY_ID_STRING || \
     (cls->flags & CLS_IS_BASIC_NUMBER))

#define G_IS_VALID_CONDITION_CLS_ID(cls_id) \
    (cls_id <= LILY_ID_BYTE || \
     cls_id == LILY_ID_BOOLEAN || \
     cls_id == LILY_ID_LIST)

#endif
