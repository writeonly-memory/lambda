#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

struct obj_s
{
    enum obj_type type;
    union
    {
        struct appl application;
        struct var variable;
        struct def definition;
    };
};

typedef struct
{
    unsigned id;
    char character;
} variable_list_item;


obj *parse_lambda(char *expression);
obj *evaluate(obj *input);
char *unparse_lambda(obj *expression);
void free_lambda(obj *input);

unsigned minimum_variable_id = 0; //id of the next variable to be assigned

int main()
{
    char command[64];
    char expression[256];

    while (1)
    {
        printf("> ");
        fgets(command, sizeof(command), stdin);
        if (strcmp(command, "help\n") == 0)
        {
            printf("List of commands:\neval - takes in a lambda expression then gives the simplified output\ndef - defines a new shorthand for an expression\nlist - lists all shorthand expressions\nexit - exits the program\n");
        }
        else if (strcmp(command, "eval\n") == 0)
        {
            printf("Expression: ");
            fgets(expression, sizeof(expression), stdin);
            obj *parsed_expression = parse_lambda(expression);

            obj *ouput = evaluate(parsed_expression);
            char *unparsed_output = unparse_lambda(output);
            printf(unparsed_output);
            
            free(unparsed_output);
            free_lambda(parsed_expression);
            free_lambda(output);
        }
        else
        {
            printf("Command not found: try \"help\" for a list of commands\n");
        }
    }
    return 0;
}

obj *parse_lambda(char *expression)
{
    variable_list_item variable_list[256]; //so technically any character even unprintable could be put into there
    unsigned char minimum_variable_index = 0;
    unsigned length = strlen(expression);
    unsigned iterator = 0;
    obj *output_root = malloc(sizeof(obj));

    while (iterator < length)
    {
        if (expression[iterator] == '\\')
        {
            output_root->type = definition;
            variable_list[minimum_variable_index] = expression[iterator + 1];
            output_root->definition.input_id = minimum_variable_id;
            minimum_variable_id++;
        }
    }

    return output_root;
}

void free_lambda(obj *input)
{
    if (input->type == variable)
    {
        free(input);
    }
    else if (input->type == definition)
    {
        free_lambda(input->definition.body);
        free(input);
    }
    else if (input->type == application)
    {
        free_lambda(input->application.input);
        free_lambda(input->application.function);
        free(input);
    }
    else {printf("ERROR: input to free_lambda isn't a correct lambda expression.\n");}
}
