#ifndef SYMBOLS_H
#define SYMBOLS_H

#define MAX_SYMBOLS 1000
#define MAX_SCOPE_DEPTH 10

typedef enum {
    STATIC_KIND,
    FIELD_KIND, 
    ARG_KIND,
    VAR_KIND,
    CLASS_KIND,
    SUBROUTINE_KIND,
    NONE_KIND
} SymbolKind;

typedef struct {
    int static_count;
    int field_count;
    int arg_count;
    int var_count;
} KindCounter;

typedef struct {
    char name[256];           
    char type[256];          
    SymbolKind kind;          
    int scope_level;          
    int index;                
    int is_defined;           
    char class_name[256];     
    int var_count;
    int field_count;
    char subroutine_name[512];
} Symbol;

// Symbol table initialization
void InitSymbolTable();

// Scope management
void EnterScope();
void ExitScope();

// Symbol manipulation
int AddSymbol(char* name, char* type, SymbolKind kind);
int LookupSymbol(char* name);
SymbolKind GetKind(int index);
char* GetType(int index);
int GetIndex(int index);
char* KindToString(SymbolKind kind);
void CleanupSymbolTable();
int GetCountOfKind(SymbolKind kind);
int IsSymbolDefined(char* name);
void MarkSymbolAsDefined(char* name);

// Class and method handling
int IsInClassScope();
int IsClass(char* name);
void SetCurrentClass(char* name);
char* GetCurrentClass();
int IsClassMember(char* className, char* memberName);

// Debugging
char* GetSymbolType(char* name);
int GetCountOfKindInScope(SymbolKind kind, int scopeLevel);
int CountSymbolsInCurrentScopeRange(SymbolKind kind);

#endif 