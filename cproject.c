#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// ==========================================
// CONFIGURATION
// ==========================================
#define MAX_VARS 50
#define MAX_LINE_LEN 256
#define VAR_NAME_LEN 20
#define MAX_TOKENS 100
#define MAX_HISTORY 5  // Store last 5 commands

// ==========================================
// DATA STRUCTURES
// ==========================================

struct Variable {
    char name[VAR_NAME_LEN];
    int value;
};

struct Variable memory[MAX_VARS];
int varCount = 0;

// History buffer
char history[MAX_HISTORY][MAX_LINE_LEN];
int historyCount = 0;

// Global flag to know if we are reading from user or file
// 1 = User typing (store history), 0 = File running (no history)
int isInteractive = 1; 

// ==========================================
// HELPER FUNCTIONS
// ==========================================

int ipow(int base, int exp) {
    int res = 1;
    for (int i = 0; i < exp; i++) res *= base;
    return res;
}

int isOperator(char c) {
    return (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^');
}

int getVariableValue(char *name) {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(memory[i].name, name) == 0) {
            return memory[i].value;
        }
    }
    printf("Error: Variable '%s' not found! Using 0.\n", name);
    return 0;
}

void saveVariable(char *name, int val) {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(memory[i].name, name) == 0) {
            memory[i].value = val;
            return;
        }
    }
    strcpy(memory[varCount].name, name);
    memory[varCount].value = val;
    varCount++;
}

// ----------------------
// NEW: Feature Functions
// ----------------------

// Restored Function: List all variables
void listVariables() {
    printf("--- Memory Dump ---\n");
    if (varCount == 0) printf(" (empty)\n");
    for(int i=0; i<varCount; i++) {
        printf(" [%s] = %d\n", memory[i].name, memory[i].value);
    }
    printf("-------------------\n");
}

void addToHistory(char *line) {
    if (!isInteractive) return; // Don't store file lines in history

    // Shift old history down
    for (int i = MAX_HISTORY - 1; i > 0; i--) {
        strcpy(history[i], history[i-1]);
    }
    // Add new line at top
    strcpy(history[0], line);
    if (historyCount < MAX_HISTORY) historyCount++;
}

void printHistory() {
    printf("--- Command History ---\n");
    for (int i = 0; i < historyCount; i++) {
        printf(" %d: %s\n", i + 1, history[i]);
    }
    printf("-----------------------\n");
}

void showHelp() {
    printf("--- Help Menu ---\n");
    printf("  Math:    +, -, *, /, %% (mod), ^ (pow)\n");
    printf("           ( ) for grouping\n");
    printf("  Vars:    x = 10, print x\n");
    printf("  Comment: # This is a comment\n");
    printf("  Cmds:    vars    : List variables\n");
    printf("           history : Show last commands\n");
    printf("           run <f> : Execute code from file\n");
    printf("           clear   : Clear screen\n");
    printf("           exit    : Quit program\n");
    printf("-----------------\n");
}

// ==========================================
// EXPRESSION EVALUATOR
// ==========================================

int evaluateExpression(char *expr) {
    int values[MAX_TOKENS];
    char ops[MAX_TOKENS];
    int valIdx = 0, opIdx = 0, tIdx = 0;
    char token[VAR_NAME_LEN];

    for (int i = 0; expr[i] != '\0'; i++) {
        if (isspace(expr[i])) continue;

        // Parentheses
        if (expr[i] == '(') {
            int bc = 1;
            int j = i + 1;
            while (expr[j] != '\0') {
                if (expr[j] == '(') bc++;
                else if (expr[j] == ')') bc--;
                if (bc == 0) break;
                j++;
            }

            if (bc != 0) {
                printf("Error: Unbalanced parentheses!\n");
                return 0;
            }

            char subExpr[MAX_LINE_LEN];
            int len = j - (i + 1);
            strncpy(subExpr, expr + i + 1, len);
            subExpr[len] = '\0';

            values[valIdx++] = evaluateExpression(subExpr);
            i = j;
        }
        // Numbers
        else if (isdigit(expr[i])) {
            tIdx = 0;
            while (isdigit(expr[i])) token[tIdx++] = expr[i++];
            token[tIdx] = '\0';
            i--;
            values[valIdx++] = atoi(token);
        }
        // Variables
        else if (isalpha(expr[i])) {
            tIdx = 0;
            while (isalnum(expr[i])) token[tIdx++] = expr[i++];
            token[tIdx] = '\0';
            i--;
            values[valIdx++] = getVariableValue(token);
        }
        // Operators
        else if (isOperator(expr[i])) {
            ops[opIdx++] = expr[i];
        }
    }

    // PASS 0: Power (^)
    for (int i = 0; i < opIdx; i++) {
        if (ops[i] == '^') {
            int res = ipow(values[i], values[i+1]);
            values[i] = res;

            for (int k = i + 1; k < valIdx - 1; k++) values[k] = values[k+1];
            for (int k = i; k < opIdx - 1; k++) ops[k] = ops[k+1];

            valIdx--; opIdx--; i--;
        }
    }

    // PASS 1: *, /, %
    for (int i = 0; i < opIdx; i++) {
        if (ops[i] == '*' || ops[i] == '/' || ops[i] == '%') {
            int v1 = values[i], v2 = values[i+1], res = 0;
            if (ops[i] == '*') res = v1 * v2;
            else if (ops[i] == '/') res = (v2 != 0) ? v1 / v2 : 0;
            else if (ops[i] == '%') res = (v2 != 0) ? v1 % v2 : 0;

            values[i] = res;
            for (int k = i + 1; k < valIdx - 1; k++) values[k] = values[k+1];
            for (int k = i; k < opIdx - 1; k++) ops[k] = ops[k+1];

            valIdx--; opIdx--; i--;
        }
    }

    // PASS 2: +, -
    int finalResult = values[0];
    int vpos = 1;
    for (int i = 0; i < opIdx; i++) {
        if (ops[i] == '+') finalResult += values[vpos++];
        else if (ops[i] == '-') finalResult -= values[vpos++];
    }

    return finalResult;
}


// ==========================================
// CORE LOGIC
// ==========================================

void processLine(char *line) {
    // 1. Remove newline
    line[strcspn(line, "\n")] = 0;
    
    // 2. Handle Inline Comments (Strip content after #)
    char *comment = strchr(line, '#');
    if (comment != NULL) {
        *comment = '\0';
    }

    // Ignore empty lines
    if (strlen(line) == 0) return;

    // 3. Add valid commands to history
    addToHistory(line);

    // Command: help
    if (strcmp(line, "help") == 0) {
        showHelp();
        return;
    }

    // Command: vars
    if (strcmp(line, "vars") == 0) {
        listVariables();
        return;
    }

    // Command: history
    if (strcmp(line, "history") == 0) {
        printHistory();
        return;
    }

    // Command: clear
    if (strcmp(line, "clear") == 0) {
        #ifdef _WIN32
            system("cls");
        #else
            system("clear");
        #endif
        return;
    }

    // Command: run <filename>
    if (strncmp(line, "run ", 4) == 0) {
        char *filename = line + 4;
        FILE *file = fopen(filename, "r");
        if (!file) {
            printf("Error: Could not open file '%s'\n", filename);
            return;
        }
        printf(">>> Running script: %s\n", filename);
        
        // Switch to non-interactive mode (stop saving history)
        int prevMode = isInteractive;
        isInteractive = 0;

        char fileLine[MAX_LINE_LEN];
        while (fgets(fileLine, MAX_LINE_LEN, file)) {
            processLine(fileLine);
        }
        
        // Restore mode
        isInteractive = prevMode;
        
        printf(">>> End of script.\n");
        fclose(file);
        return;
    }

    // Assignment
    char *equalSign = strchr(line, '=');
    if (equalSign != NULL) {
        *equalSign = '\0'; 
        char *lhs = line;
        char *rhs = equalSign + 1;

        char varName[VAR_NAME_LEN];
        int vIdx = 0;
        for(int i=0; lhs[i]!='\0'; i++) {
            if(!isspace(lhs[i])) varName[vIdx++] = lhs[i];
        }
        varName[vIdx] = '\0';

        int result = evaluateExpression(rhs);
        saveVariable(varName, result);
        printf("Executed: %s = %d\n", varName, result);
        return;
    }

    // Print
    if (strncmp(line, "print", 5) == 0) {
        int result = evaluateExpression(line + 5);
        printf("OUTPUT: %d\n", result);
        return;
    }

    // Raw Expression
    int result = evaluateExpression(line);
    printf("Result: %d\n", result);
}

// ==========================================
// MAIN
// ==========================================
int main() {
    printf("=== ADVANCED C INTERPRETER ===\n");
    printf("Type 'help' for commands.\n");
    printf("------------------------------\n");

    char buffer[MAX_LINE_LEN];

    while (1) {
        printf(">> "); 
        if (fgets(buffer, MAX_LINE_LEN, stdin) == NULL) break;
        if (strcmp(buffer, "exit\n") == 0) break;
        processLine(buffer);
    }
    return 0;
}
