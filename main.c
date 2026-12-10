#include <stdio.h>
#include <stdlib.h>

typedef struct obj_s obj;

enum obj_type
{
    application,
    definition,
    variable
};

struct appl
{
    obj *function;
    obj *input;
};

struct var
{
    unsigned id;
};

struct def
{
    unsigned input_id;
    obj *body;
};

struct
{
    enum obj_type type;
    union
    {
        struct appl application;
        struct var variable;
        struct def definition;
    };
} obj_s;

int main()
{
    return 0;
}
