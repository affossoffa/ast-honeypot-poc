#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"

int yyparse(void);

void initialize(void);
void semantic_analysis(A_NODE *);
void print_sem_ast(A_NODE *);
void code_generation(A_NODE *);

extern FILE *yyin;

extern A_NODE *root;
extern int semantic_err;
extern int gen_err;

FILE *fout;

int line_no = 1;
int syntax_error = 0;

int main(int argc, char *argv[])
{
    char *input_file;
    char *output_file = "a.asm";

    int result;

    /* Command-line argument processing */

    if (argc == 2) {

        input_file = argv[1];
    }

    else if (argc == 4 &&
             strcmp(argv[1], "-o") == 0) {

        output_file = argv[2];
        input_file = argv[3];
    }

    else {

        fprintf(stderr,
            "Usage: %s [-o output] source\n",
            argv[0]);

        return EXIT_FAILURE;
    }

    /* Prevent overwriting source file */

    if (strcmp(input_file, output_file) == 0) {

        fprintf(stderr,
            "Input and output files must differ\n");

        return EXIT_FAILURE;
    }

    /* Open source file */

    yyin = fopen(input_file, "r");

    if (!yyin) {

        fprintf(stderr,
            "Cannot open input file: %s\n",
            input_file);

        return EXIT_FAILURE;
    }

    /* Initialize compiler */

    initialize();

    /* Syntax analysis */

    result = yyparse();

    fclose(yyin);

    if (result != 0 ||
        syntax_error != 0 ||
        root == NIL) {

        fprintf(stderr,
            "Syntax analysis failed\n");

        return EXIT_FAILURE;
    }

    /* Semantic analysis */

    semantic_analysis(root);

    if (semantic_err != 0) {

        fprintf(stderr,
            "Semantic analysis failed\n");

        return EXIT_FAILURE;
    }

    /* Print semantic AST */

    print_sem_ast(root);

    /* Open assembly output file */

    fout = fopen(output_file, "w");

    if (!fout) {

        fprintf(stderr,
            "Cannot open output file: %s\n",
            output_file);

        return EXIT_FAILURE;
    }

    /* Code generation */

    code_generation(root);

    result = fclose(fout);

    if (gen_err != 0 || result != 0) {

        remove(output_file);

        fprintf(stderr,
            "Code generation failed\n");

        return EXIT_FAILURE;
    }

    printf("\nCode generation completed\n");
    printf("Output file: %s\n", output_file);

    return EXIT_SUCCESS;
}

int yywrap(void)
{
    return 1;
}
