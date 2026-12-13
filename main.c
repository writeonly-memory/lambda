#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define EXPRESSION_LENGTH 256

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


obj *parse_lambda(char *expression, variable_list_item *variable_list, unsigned char minimum_variable_index);
obj *evaluate(obj *input);
char *unparse_lambda(obj *expression);
void free_lambda(obj *input);

unsigned minimum_variable_id = 0; //id of the next variable to be assigned

int main()
{
    char command[64];
    char expression[EXPRESSION_LENGTH];
    reset_variable_list();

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
            obj *parsed_expression = parse_lambda(expression, NULL, 0);

            obj *ouput = evaluate(parsed_expression);
            char *unparsed_output = unparse_lambda(output);
            printf(unparsed_output);
            
            free(unparsed_output);
            free_lambda(parsed_expression);
            free_lambda(output);
        }
        else if (strcmp(command, "exit\n") == 0)
        {
            break;
        }
        else
        {
            printf("Command not found: try \"help\" for a list of commands\n");
        }
    }
    return 0;
}

obj *parse_lambda(char *expression, variable_list_item *variable_list, unsigned char minimum_variable_index)
{
    unsigned length = strlen(expression);
    unsigned iterator = 0;
    if ((expression[0] == '(') && (expression[length - 1] == ')'))
    {
        char new[EXPRESSION_LENGTH];
        strncpy(new, expression + 1, EXPRESSION_LENGTH);
        new[length - 2] = '\0';
        return parse_lambda(new, variable_list, minimum_variable_index);
    }

    obj *output = malloc(sizeof(obj));
    int application_index = -1;

    unsigned paranthesis_number = 0;
    for (iterator = 0; iterator < length; iterator++)
    {
        switch (expression[iterator])
        {
            case '(':
                paranthesis_number++;
                break;
            case ')':
                paranthesis_number--;
                break;
            case ' ':
                if (paranthesis_number == 0) application_index = iterator;
                break;
        }
    }

    if (application_index != -1)
    {
        output->type = application;
        char new[EXPRESSION_LENGTH];
        strncpy(new, expression, EXPRESSION_LENGTH);
        new[application_index] = '\0';
        output->application.function = parse_lambda(new, variable_list, minimum_variable_index);
        output->application.input = parse_lambda(new + application_index + 1, variable_list, minimum_variable_index);
    }
    else if (expression[0] == '\\')
    {
        output->type = definition;
        output->definition.input_id = minimum_variable_id;

        variable_list_item *new_variable_list;

        if (variable_list == NULL)
        {
            new_variable_list = calloc(256, sizeof(variable_list_item));
        }
        new_variable_list[minimum_variable_index].character = expression[1];
        new_variable_list[minimum_variable_index].id = minimum_variable_id;
        output->definition.body = parse_lambda(expression + 3, new_variable_list, minimum_variable_index + 1);
        minimum_variable_id++;
    }

    return output;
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