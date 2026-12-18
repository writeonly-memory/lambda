#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define EXPRESSION_LENGTH 256
#define VARIABLE_MAP_LENGTH 256
#define MAX_SHORTCUT_NAME_LENGTH 64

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

typedef struct
{
    unsigned original_id;
    unsigned new_id;
} variable_map_item;

typedef struct
{
    obj *expression;
    char string[MAX_SHORTCUT_NAME_LENGTH];
} shortcut_item;



obj *parse_lambda(char *expression, variable_list_item *variable_list, unsigned char minimum_variable_index);
obj *evaluate(obj *input); //makes a simplified copy of input
obj *copy_lambda(obj *source, variable_map_item *variable_map, unsigned minimum_variable_index);
char *unparse_lambda(obj *expression, variable_list_item *variable_list, unsigned char minimum_variable_index); //allocates string outputted
void free_lambda(obj *input);
void replace_variable_id(obj *expression, unsigned original_id, unsigned new_id); //modifies given expression
void replace_variable(obj *expression, unsigned id, obj *new); //modifies given expression

unsigned minimum_variable_id = 1; //id of the next variable to be assigned id of 0 is error
char variable_char_list[] = "abcdxyzefghijklmnopqrstuvwABCDEFGHIJKLMNOPQRSTUVWXYZ";
shortcut_item shortcut_list[64];
unsigned char minimum_shortcut_id = 0;

int main()
{
    char command[64];
    char expression[EXPRESSION_LENGTH];
    memset(shortcut_list, 0, 64 * sizeof(shortcut_item));

    while (1)
    {
        printf("> ");
        fgets(command, sizeof(command), stdin);
        if (strcmp(command, "help\n") == 0)
        {
            printf("List of commands:\neval - takes in a lambda expression then gives the simplified output\ndef - defines a new shorthand for an expression\nlist - lists all shorthand expressions\nexit - exits the program\n");
        }
        else if (strcmp(command, "test\n") == 0)
        {
            printf("Expression: ");
            fgets(expression, sizeof(expression), stdin);
            expression[strcspn(expression, "\n")] = '\0';
            obj *parsed_expression = parse_lambda(expression, NULL, 0);

            char *unparsed_output = unparse_lambda(parsed_expression, NULL, 0);
            printf("%s\n", unparsed_output);
            
            free(unparsed_output);
            free_lambda(parsed_expression);
        }
        else if (strcmp(command, "eval\n") == 0)
        {
            printf("Expression: ");
            fgets(expression, sizeof(expression), stdin);
            expression[strcspn(expression, "\n")] = '\0';
            obj *parsed_expression = parse_lambda(expression, NULL, 0);
            if (parsed_expression == NULL)
            {
                printf("ERROR main: expression parsing error\n");
                continue;
            }

            obj *output = evaluate(parsed_expression);
            char *unparsed_output = unparse_lambda(output, NULL, 0);
            printf("%s\n", unparsed_output);
            
            free(unparsed_output);
            free_lambda(parsed_expression);
            free_lambda(output);
        }
        else if (strcmp(command, "def\n") == 0)
        {
            if (minimum_shortcut_id > 63)
            {
                printf("Too many shortcuts already in place. Please exit then reopen to add another shortcut\n");
                continue;
            }
            printf("Shortcuts cannot contain \\ or whitespace\nShortcut name: ");
            fgets(shortcut_list[minimum_shortcut_id].string, MAX_SHORTCUT_NAME_LENGTH, stdin);
            shortcut_list[minimum_shortcut_id].string[strcspn(shortcut_list[minimum_shortcut_id].string, "\n")] = '\0';

            printf("Expression: ");
            fgets(expression, sizeof(expression), stdin);
            expression[strcspn(expression, "\n")] = '\0';

            obj *parsed_expression = parse_lambda(expression, NULL, 0);
            shortcut_list[minimum_shortcut_id].expression = parsed_expression;

            minimum_shortcut_id++;
        }
        else if (strcmp(command, "list\n") == 0)
        {
            char *unparsed_expression;
            printf("Current shortcuts:\n\n");
            for (unsigned index = 0; index < minimum_shortcut_id; index++)
            {
                unparsed_expression = unparse_lambda(shortcut_list[index].expression, NULL, 0);
                printf("%s:\t%s\n", shortcut_list[index].string, unparsed_expression);
                free(unparsed_expression);
            }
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

    for (unsigned index = 0; index < minimum_shortcut_id; index++)
    {
        free_lambda(shortcut_list[index].expression);
    }
    return 0;
}

obj *parse_lambda(char *expression, variable_list_item *variable_list, unsigned char minimum_variable_index)
{
    unsigned length = strlen(expression);
    unsigned iterator = 0;
    int paranthesis_number = 0;
    if (expression[0] == '(')
    {
        for (int i = 0; i < length; i++)
        {
            if ((i == (length - 1)) && (paranthesis_number != 0))
            {
                char new[EXPRESSION_LENGTH];
                memcpy(new, expression + 1, length - 2);
                new[length - 2] = '\0';
                return parse_lambda(new, variable_list, minimum_variable_index);
            }
            if (expression[i] == '(')
            {
                paranthesis_number++;
            }
            else if (expression[i] == ')')
            {
                paranthesis_number--;
            }
            if (paranthesis_number == 0)
            {
                break;
            }
        }
    }

    obj *output = malloc(sizeof(obj));
    int application_index = -1;

    //if variable
    if (length == 1)
    {
        if (variable_list == NULL)
        {
            printf("ERROR parse_lambda: No variable list but variable put: Variable '%c' not defined.\n", expression[0]);
            free(output);
            return NULL;
        }
        output->type = variable;
        output->variable.id = 0;
        for (int i = 0; i < 256; i++)
        {
            if (expression[0] == variable_list[i].character)
            {
                output->variable.id = variable_list[i].id;
            }
        }

        if (output->variable.id == 0)
        {
            printf("ERROR parse_lambda: Variable '%c' not found\n", expression[0]);
            free(output);
            return NULL;
        }
        else
        {
            return output;
        }
    }

    paranthesis_number = 0;
    for (iterator = 0; iterator < length; iterator++)
    {
        switch (expression[iterator])
        {
            case '(':
                paranthesis_number++;
                break;
            case ')':
                paranthesis_number--;
                if (paranthesis_number < 0)
                {
                    printf("ERROR parse_lambda: too many closing parenthesis\n");
                    free(output);
                    return NULL;
                }
                break;
            case ' ':
                if (paranthesis_number == 0) application_index = iterator;
                break;
        }
    }

    if (paranthesis_number != 0)
    {
        printf("ERROR parse_lambda: too little closinh parenthesis\n");
        free(output);
        return NULL;
    }

    //if application
    if (application_index != -1)
    {
        output->type = application;
        char new[EXPRESSION_LENGTH];
        strncpy(new, expression, EXPRESSION_LENGTH);
        new[application_index] = '\0';
        output->application.function = parse_lambda(new, variable_list, minimum_variable_index);
        output->application.input = parse_lambda(new + application_index + 1, variable_list, minimum_variable_index);
        if ((output->application.function == NULL) || (output->application.input == NULL))
        {
            printf("ERROR parse_lambda: error messages above\n");
            free_lambda(output); //recurses anyway
            return NULL;
        }
    }
    //if definition
    else if (expression[0] == '\\')
    {
        if (length < 4)
        {
            printf("ERROR: parse_lambda: incorrect syntax with expression: \"%s\"\n", expression);
            free(output);
            return NULL;
        }
        else if (expression[2] != '.')
        {
            printf("ERROR: parse_lambda: No period to start definition with expression: \"%s\"\n", expression);
            free(output);
            return NULL;
        }
        output->type = definition;
        output->definition.input_id = minimum_variable_id;

        variable_list_item *new_variable_list = calloc(256, sizeof(variable_list_item));

        if (variable_list != NULL)
        {
            memcpy(new_variable_list, variable_list, 256 * sizeof(variable_list_item));
        }

        new_variable_list[minimum_variable_index].character = expression[1];
        new_variable_list[minimum_variable_index].id = minimum_variable_id;
        minimum_variable_id++;
        output->definition.body = parse_lambda(expression + 3, new_variable_list, minimum_variable_index + 1);

        free(new_variable_list);
        if (output->definition.body == NULL)
        {
            printf("ERROR parse_lambda: Body of definition has incorrect syntax: error messages above\n");
            free(output);
            return NULL;
        }
    }
    else
    {
        free(output);
        for (unsigned i = 0; i < minimum_shortcut_id; i++)
        {
            if (strcmp(shortcut_list[i].string, expression) == 0)
            {
                output = copy_lambda(shortcut_list[i].expression, NULL, 0);
                return output;
            }
        }
        printf("ERROR parse_lambda: shortcut \"%s\" not found\n", expression);
        return NULL;
    }

    return output;
}

char *unparse_lambda(obj *expression, variable_list_item *variable_list, unsigned char minimum_variable_index)
{
    char *output;

    if (expression->type == variable)
    {
        output = malloc(2);
        output[1] = '\0';

        for (int i = 0; i < minimum_variable_index; i++)
        {
            if (variable_list[i].id == expression->variable.id)
            {
                output[0] = variable_list[i].character;
                return output;
            }
        }
        printf("ERROR unparse_lambda: variable not defined\n");
        free(output);
        return NULL;
    }
    else if (expression->type == definition)
    {
        char header[4] = "\\a.";
        if (minimum_variable_index >= strlen(variable_char_list))
        {
            printf("ERROR unparse_lambda: too many variables\n");
            return NULL;
        }

        variable_list_item new_variable_list[256];
        if (variable_list != NULL)
        {
            memcpy(new_variable_list, variable_list, 256 * sizeof(variable_list_item));
        }
        else
        {
            memset(new_variable_list, 0, 256 * sizeof(variable_list_item));
        }

        new_variable_list[minimum_variable_index].character = variable_char_list[minimum_variable_index];
        new_variable_list[minimum_variable_index].id = expression->definition.input_id;
        header[1] = variable_char_list[minimum_variable_index];

        char *body = unparse_lambda(expression->definition.body, new_variable_list, minimum_variable_index + 1);

        if (body == NULL)
        {
            printf("ERROR unparse_lambda: recursive failure\n");
            return NULL;
        }

        output = malloc(strlen(body) + 6); //NULL terminator and 3 characters of header and 2 parenthesis maybe
        strcpy(output, header);
        if ((expression->definition.body->type == variable) || (expression->definition.body->type == definition))
        {
            strcat(output, body);
        }
        else
        {
            strcat(output, "(");
            strcat(output, body);
            strcat(output, ")");
        }

        free(body);

        return output;
    }
    else if (expression->type == application)
    {
        char *function_half = unparse_lambda(expression->application.function, variable_list, minimum_variable_index);
        char *input_half = unparse_lambda(expression->application.input, variable_list, minimum_variable_index);

        if ((function_half == NULL) || (input_half == NULL))\
        {
            free(function_half);
            free(input_half);

            printf("ERROR unparse_lambda: recursive error\n");
            return NULL;
        }

        if (expression->application.input->type == application)
        {
            output = malloc(strlen(function_half) + strlen(input_half) + 4); //extra space for NULL, space and parenthesis
            strcpy(output, function_half);
            strcat(output, " (");
            strcat(output, input_half);
            strcat(output, ")");
        }
        else
        {
            output = malloc(strlen(function_half) + strlen(input_half) + 2); //space and NULL
            strcpy(output, function_half);
            strcat(output, " ");
            strcat(output, input_half);
        }

        free(function_half);
        free(input_half);

        return output;
    }
    else
    {
        printf("ERROR unparse_lambda: corrupted type information\n");
        return NULL;
    }
}

obj *copy_lambda(obj *source, variable_map_item *variable_map, unsigned minimum_variable_index)
{
    if (source == NULL)
    {
        printf("ERROR copy_lambda: source set to NULL\n");
        return NULL;
    }
    obj *output = malloc(sizeof(obj));
    output->type = source->type;

    if (source->type == variable)
    {
        output->variable.id = source->variable.id;
        if (variable_map != NULL)
        {
            for (int i = 0; i < VARIABLE_MAP_LENGTH; i++)
            {
                if (variable_map[i].original_id == source->variable.id)
                {
                    output->variable.id = variable_map[i].new_id;
                    break;
                }
            }
        }

        return output;
    }
    else if (source->type == definition)
    {
        variable_map_item new_variable_map[VARIABLE_MAP_LENGTH];
        if (variable_map != NULL)
        {
            memcpy(new_variable_map, variable_map, VARIABLE_MAP_LENGTH * sizeof(variable_map_item));
        }
        else
        {
            memset(new_variable_map, 0, VARIABLE_MAP_LENGTH * sizeof(variable_map_item));
        }
        output->definition.input_id = minimum_variable_id;
        new_variable_map[minimum_variable_index].new_id = minimum_variable_id;
        new_variable_map[minimum_variable_index].original_id = source->definition.input_id;
        minimum_variable_id++;
        output->definition.body = copy_lambda(source->definition.body, new_variable_map, minimum_variable_index + 1);

        if (output->definition.body == NULL)
        {
            printf("ERROR copy_lambda: recursive failure\n");
            free(output);
            return NULL;
        }
    }
    else if (source->type == application)
    {
        output->application.input = copy_lambda(source->application.input, variable_map, minimum_variable_index);
        output->application.function = copy_lambda(source->application.function, variable_map, minimum_variable_index);
    
        if ((output->application.input == NULL) || (output->application.function == NULL))
        {
            free_lambda(output);
            printf("ERROR copy_lambda: recursive failure\n");
            return NULL;
        }
    }

    return output;
}

obj *evaluate(obj *input)
{
    obj *output = NULL;

    if (input == NULL)
    {
        printf("ERROR evaluate: NULL obj given.\n");
        return NULL;
    }
    if (input->type == application)
    {
        if (input->application.function->type == definition)
        {
            //beta-reducing time
            output = copy_lambda(input->application.function->definition.body, NULL, 0);
            replace_variable(output, input->application.function->definition.input_id, input->application.input);
            obj *next_pass = evaluate(output);
            free_lambda(output);
            return next_pass;
        }
        else
        {
            output = malloc(sizeof(obj));

            output->type = application;
            output->application.function = evaluate(input->application.function);
            output->application.input = evaluate(input->application.input);

            if (output->application.function->type == definition)
            {
                obj *next_pass = evaluate(output);
                free_lambda(output);
                return next_pass;
            }

            return output;
        }
    }
    else if (input->type == variable)
    {
        output = copy_lambda(input, NULL, 0);
        return output;
    }
    else if (input->type == definition)
    {
        output = malloc(sizeof(obj));

        output->type = definition;
        output->definition.input_id = input->definition.input_id;
        output->definition.body = evaluate(input->definition.body);

        return output;
    }
    else
    {
        printf("ERROR evaluate: incomplete object given.\n");
        return NULL;
    }
}

void replace_variable(obj *expression, unsigned id, obj *new)
{
    if (expression == NULL)
    {
        printf("WARNING replace_variable: NULL object given\n");
    }
    else if (expression->type == variable)
    {
        if (expression->variable.id == id)
        {
            obj *new_copy = copy_lambda(new, NULL, 0);
            memcpy(expression, new_copy, sizeof(obj));
            free(new_copy);
        }
    }
    else if (expression->type == definition)
    {
        replace_variable(expression->definition.body, id, new);
    }
    else if (expression->type == application)
    {
        replace_variable(expression->application.input, id, new);
        replace_variable(expression->application.function, id, new);
    }
    else {printf("ERROR replace_variable: Incomplete expression given.\n");}
}

void replace_variable_id(obj *expression, unsigned original_id, unsigned new_id)
{
    if (expression == NULL)
    {
        printf("WARNING replace_variable_id: NULL object given\n");
    }
    else if (expression->type == variable)
    {
        if (expression->variable.id == original_id)
        {
            expression->variable.id = new_id;
        }
    }
    else if (expression->type == definition)
    {
        replace_variable_id(expression->definition.body, original_id, new_id);
    }
    else if (expression->type == application)
    {
        replace_variable_id(expression->application.input, original_id, new_id);
        replace_variable_id(expression->application.function, original_id, new_id);
    }
    else {printf("ERROR replace_variable_id: Incomplete expression given.\n");}
}

void free_lambda(obj *input)
{
    if (input == NULL)
    {
        printf("WARNING free_lambda: NULL object attempted to be freed\n");
    }
    else if (input->type == variable)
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
    else {free(input); printf("WARNING free_lambda: Incomplete expression given.\n");}
}
