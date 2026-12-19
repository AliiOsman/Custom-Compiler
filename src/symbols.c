#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbols.h"

// Global symbol table - accessible across all files
Symbol symbol_table[MAX_SYMBOLS];
int symbol_count = 0;
int current_scope = 0;
int current_pass = 1;  

KindCounter kind_counters[MAX_SCOPE_DEPTH];
char current_class[256] = "";

int scope_start[MAX_SCOPE_DEPTH];
extern int current_pass;  // Pass 1 or Pass 2
int CountSymbolsInCurrentScopeRange(SymbolKind kind) {
  if (current_scope <= 0) {

    return 0;  
  }

  int count = 0;
  int startIndex = scope_start[current_scope];

  for (int i = startIndex; i < symbol_count; i++) {
    if (symbol_table[i].scope_level == current_scope &&
        symbol_table[i].kind == kind) {
      count++;
    }
  }
  return count;
}
// Initialize the symbol table
void InitSymbolTable() {
  if (symbol_count > 0) {
    return;
  }

  if (current_pass == 1) {  // Only reset fully on the very first pass 1
    symbol_count = 0;
    current_scope = 0;  // Start at global scope
    memset(symbol_table, 0, sizeof(symbol_table));
    memset(kind_counters, 0, sizeof(kind_counters));
    memset(current_class, 0, sizeof(current_class));
    scope_start[0] = 0;  // Initialize scope 0 start

    char saved_class[256];

    AddSymbol("Math", "Math", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Math");
    AddSymbol("abs", "int", SUBROUTINE_KIND);
    AddSymbol("multiply", "int", SUBROUTINE_KIND);
    AddSymbol("divide", "int", SUBROUTINE_KIND);
    AddSymbol("min", "int", SUBROUTINE_KIND);
    AddSymbol("max", "int", SUBROUTINE_KIND);
    AddSymbol("sqrt", "int", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Array", "Array", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Array");
    AddSymbol("new", "Array", SUBROUTINE_KIND);
    AddSymbol("dispose", "void", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Memory", "Memory", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Memory");
    AddSymbol("peek", "int", SUBROUTINE_KIND);
    AddSymbol("poke", "void", SUBROUTINE_KIND);
    AddSymbol("alloc", "Array", SUBROUTINE_KIND);
    AddSymbol("deAlloc", "void", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Screen", "Screen", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Screen");
    AddSymbol("clearScreen", "void", SUBROUTINE_KIND);
    AddSymbol("setColor", "void", SUBROUTINE_KIND);
    AddSymbol("drawPixel", "void", SUBROUTINE_KIND);
    AddSymbol("drawLine", "void", SUBROUTINE_KIND);
    AddSymbol("drawRectangle", "void", SUBROUTINE_KIND);
    AddSymbol("drawCircle", "void", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Keyboard", "Keyboard", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Keyboard");
    AddSymbol("readChar", "char", SUBROUTINE_KIND);
    AddSymbol("readInt", "int", SUBROUTINE_KIND);
    AddSymbol("keyPressed", "char", SUBROUTINE_KIND);
    AddSymbol("readLine", "String", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Output", "Output", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Output");
    AddSymbol("moveCursor", "void", SUBROUTINE_KIND);
    AddSymbol("init", "void", SUBROUTINE_KIND);
    AddSymbol("printString", "void", SUBROUTINE_KIND);
    AddSymbol("printInt", "void", SUBROUTINE_KIND);
    AddSymbol("printChar", "void", SUBROUTINE_KIND);
    AddSymbol("backSpace", "void", SUBROUTINE_KIND);
    AddSymbol("println", "void", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("String", "String", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "String");
    AddSymbol("new", "String", SUBROUTINE_KIND);
    AddSymbol("charAt", "char", SUBROUTINE_KIND);
    AddSymbol("length", "int", SUBROUTINE_KIND);
    AddSymbol("dispose", "void", SUBROUTINE_KIND);
    AddSymbol("setCharAt", "void", SUBROUTINE_KIND);
    AddSymbol("eraseLastChar", "void", SUBROUTINE_KIND);
    AddSymbol("charAt", "char", SUBROUTINE_KIND);
    AddSymbol("appendChar", "String", SUBROUTINE_KIND);
    AddSymbol("setInt", "void", SUBROUTINE_KIND);
    AddSymbol("intValue", "int", SUBROUTINE_KIND);
    AddSymbol("newLine", "char", SUBROUTINE_KIND);
    AddSymbol("backSpace", "char", SUBROUTINE_KIND);
    AddSymbol("doubleQuote", "char", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    AddSymbol("Sys", "Sys", CLASS_KIND);
    strcpy(saved_class, current_class);
    strcpy(current_class, "Sys");
    AddSymbol("wait", "void", SUBROUTINE_KIND);
    AddSymbol("halt", "void", SUBROUTINE_KIND);
    AddSymbol("error", "void", SUBROUTINE_KIND);
    strcpy(current_class, saved_class);

    current_class[0] = '\0';  // Reset current class name
  } else {
    // In Pass 2, we don't
  }
}

// Enter a new scope level
void EnterScope() {
  current_scope++;

  if (current_scope >= MAX_SCOPE_DEPTH) {
    fprintf(stderr, "Error: Maximum scope depth exceeded\n");
    exit(EXIT_FAILURE);
  }


  if (current_pass == 1) {
    scope_start[current_scope] =
        symbol_count;  // Record start index ONLY in Pass 1
    if (current_scope >= 3) {

      kind_counters[current_scope].static_count = 0;
      kind_counters[current_scope].field_count = 0;
      kind_counters[current_scope].arg_count = 0;
      kind_counters[current_scope].var_count = 0;
    } else {
    }
  }
}

// Exit the current scope level
void ExitScope() {
  if (current_scope <= 0) {
    return;
  }

  current_scope--;
}
int GetCountOfKindInScope(SymbolKind kind, int scopeLevel) {

  switch (kind) {
    case STATIC_KIND:

      return kind_counters[scopeLevel].static_count;
    case FIELD_KIND:
      return kind_counters[scopeLevel].field_count;
    case ARG_KIND:
      return kind_counters[scopeLevel].arg_count;
    case VAR_KIND:
      return kind_counters[scopeLevel].var_count;
    default:
      return 0;
  }
}
// Add a symbol to the current scope
int AddSymbol(char* name, char* type, SymbolKind kind) {

  if (current_scope > 0 &&
      scope_start[current_scope] >
          0) {
    for (int i = scope_start[current_scope]; i < symbol_count; i++) {

      if (strcmp(symbol_table[i].name, name) == 0) {
        return 0;  // Redeclaration
      }
    }
  }

  if (symbol_count >= MAX_SYMBOLS) {
    fprintf(stderr, "Error: Symbol table overflow\n");
    exit(EXIT_FAILURE);
  }

  strcpy(symbol_table[symbol_count].name, name);
  strcpy(symbol_table[symbol_count].type, type);
  symbol_table[symbol_count].kind = kind;
  symbol_table[symbol_count].scope_level = current_scope;
  symbol_table[symbol_count].is_defined =
      1;  // Assume defined on add for simplicity here
  symbol_table[symbol_count].field_count = 0;
  if (current_scope > 0 && strlen(current_class) > 0) {
    strcpy(symbol_table[symbol_count].class_name, current_class);
  } else {
    symbol_table[symbol_count].class_name[0] =
        '\0';  // Not associated with a class
  }
  symbol_table[symbol_count].var_count = 0;  

  if (current_scope >= 0 && current_scope < MAX_SCOPE_DEPTH) {  // Bounds check
    switch (kind) {
      case STATIC_KIND:
        symbol_table[symbol_count].index =
            kind_counters[current_scope].static_count++;
        break;
      case FIELD_KIND:

        symbol_table[symbol_count].index =
            kind_counters[current_scope].field_count++;

        break;
      case ARG_KIND:
        symbol_table[symbol_count].index =
            kind_counters[current_scope].arg_count++;
        break;
      case VAR_KIND:
        symbol_table[symbol_count].index =
            kind_counters[current_scope].var_count++;
        break;
      default:  // CLASS_KIND, SUBROUTINE_KIND, NONE_KIND
        symbol_table[symbol_count].index = -1;
        break;
    }
  } else {

    symbol_table[symbol_count].index = -1;
  }

  symbol_count++;
  return 1;  // Success
}
int LookupSymbol(char* name) {
  if (strcmp(name, "this") == 0) {
    return (strlen(current_class) > 0) ? -2 : -1;
  }

  char* dot = strchr(name, '.');

  if (dot != NULL) {
    char base_name[255];
    char member_name[255];
    int base_len = dot - name;
    if (base_len >= 255 || strlen(dot + 1) >= 255) return -1;  // Error

    strncpy(base_name, name, base_len);
    base_name[base_len] = '\0';
    strcpy(member_name, dot + 1);

    int base_idx = LookupSymbol(
        base_name); 
    if (base_idx >= 0) {

      char* base_type_name = GetType(base_idx);
      if (!base_type_name) return -1;  
      for (int i = symbol_count - 1; i >= 0; i--) {
        if (strcmp(symbol_table[i].name, member_name) == 0 &&
            strcmp(symbol_table[i].class_name, base_type_name) == 0 &&
            (symbol_table[i].kind == SUBROUTINE_KIND ||
             symbol_table[i].kind == FIELD_KIND ||
             symbol_table[i].kind ==
                 STATIC_KIND))  // Allow finding methods/fields/statics this way
        {
          return i;  
        }
      }
      // If member not found for that object type
      return -1;
    } else {
      for (int i = symbol_count - 1; i >= 0; i--) {
        if (strcmp(symbol_table[i].name, member_name) == 0 &&
            strcmp(symbol_table[i].class_name, base_name) == 0 &&
            (symbol_table[i].kind == SUBROUTINE_KIND ||
             symbol_table[i].kind ==
                 STATIC_KIND))  
        {
          return i;  
        }
      }
      for (int i = symbol_count - 1; i >= 0; i--) {
        if (strcmp(symbol_table[i].name, name) == 0 &&
            symbol_table[i].kind == SUBROUTINE_KIND) {
          return i;
        }
      }

      return -1;
    }
  }


  for (int scope_to_check = current_scope; scope_to_check >= 0;
       scope_to_check--) {

    for (int i = symbol_count - 1; i >= 0; i--) {
      // Check if symbol is within an accessible scope level
      if (symbol_table[i].scope_level > scope_to_check)
        continue;  // Skip symbols defined deeper than check level
      if (symbol_table[i].scope_level < scope_to_check && scope_to_check > 0) {

      }

      // Check name match
      if (strcmp(symbol_table[i].name, name) == 0) {
        if (symbol_table[i].kind == CLASS_KIND) {
          continue;  
        }

        if (symbol_table[i].scope_level ==
                0 ||  
            strlen(symbol_table[i].class_name) ==
                0 ||  
            (strlen(current_class) > 0 &&
             strcmp(symbol_table[i].class_name, current_class) ==
                 0)  
        ) {

          if (symbol_table[i].scope_level <= current_scope) {
            return i; 
          }
        }
      }
    }
    // If checking scope 0, we are done with the chain
    if (scope_to_check == 0) break;
  }

  if (dot == NULL) {  // Only for simple names
    for (int i = 0; i < symbol_count; i++) {
      if (symbol_table[i].kind == CLASS_KIND &&
          strcmp(symbol_table[i].name, name) == 0) {
        return -3;  // Found a class name, return marker
      }
    }
  }


  return -1;  // Not found by any method
}


char* GetType(int index) {
  if (index == -2) { 
    if (strlen(current_class) > 0) {
      return current_class;
    } else {
    }
  }
  if (index == -3) {

    return NULL;  // type field
  }
  if (index >= 0 && index < symbol_count) {
    return symbol_table[index].type;
  }
  return NULL;  // Index out of bounds or -1 (not found)
}

// Helper to get type, handling class names specifically
char* GetSymbolType(char* name) {
  int idx = LookupSymbol(name);
  if (idx == -2) {  
    if (strlen(current_class) > 0) {
      return current_class;
    } else {
      return NULL;  
    }
  }
  if (idx >= 0) {                   // Found regular symbol
    return symbol_table[idx].type;  // Use the stored type
  }
  if (idx == -3) {  
    for (int i = 0; i < symbol_count; ++i) {
      if (symbol_table[i].kind == CLASS_KIND &&
          strcmp(symbol_table[i].name, name) == 0) {
        // Return the 'type' field from the class symbol entry
        return symbol_table[i].type;
      }
    }
    
    return name;  
  }
  return NULL;
}
// Get the kind of a symbol
SymbolKind GetKind(int index) {
  if (index == -2) {
    return ARG_KIND;  // "this" is treated as an argument
  }
  if (index >= 0 && index < symbol_count) {
    return symbol_table[index].kind;
  }
  return NONE_KIND;
}

// Get the index of a symbol (for variable allocation)
int GetIndex(int index) {
  if (index == -2) {
    return 0; 
  }
  if (index >= 0 && index < symbol_count) {
    return symbol_table[index].index;
  }
  return -1;
}

// Convert SymbolKind to string representation
char* KindToString(SymbolKind kind) {
  switch (kind) {
    case STATIC_KIND:
      return "static";
    case FIELD_KIND:
      return "field";
    case ARG_KIND:
      return "argument";
    case VAR_KIND:
      return "var";
    case CLASS_KIND:
      return "class";
    case SUBROUTINE_KIND:
      return "subroutine";
    default:
      return "none";
  }
}

// Cleans up the symbol table
void CleanupSymbolTable() {
  symbol_count = 0;
  current_scope = 0;
}

// Get the current number of symbols of a given kind in the current scope
int GetCountOfKind(SymbolKind kind) {
  switch (kind) {
    case STATIC_KIND:
      return kind_counters[current_scope].static_count;
    case FIELD_KIND:
      return kind_counters[current_scope].field_count;
    case ARG_KIND:
      return kind_counters[current_scope].arg_count;
    case VAR_KIND:
      return kind_counters[current_scope].var_count;
    default:
      return 0;
  }
}

// Check if a symbol is defined
int IsSymbolDefined(char* name) {
  // Special case for "this"
  if (strcmp(name, "this") == 0 && strlen(current_class) > 0) {
    return 1;
  }

  int index = LookupSymbol(name);
  if (index == -1) {
    return 0;
  }
  if (index == -2) {  
    return 1;
  }
  return symbol_table[index].is_defined;
}

// Mark a symbol as defined
void MarkSymbolAsDefined(char* name) {
  int index = LookupSymbol(name);
  if (index >= 0) {
    symbol_table[index].is_defined = 1;
  }
}

// Check if we're currently in a class scope
int IsInClassScope() { return current_scope == 1; }

// Check if a name is a declared class
int IsClass(char* name) {
  for (int i = 0; i < symbol_count; i++) {
    if (symbol_table[i].kind == CLASS_KIND &&
        strcmp(symbol_table[i].name, name) == 0) {
      return 1;
    }
  }
  return 0;
}

// Set the current class name
void SetCurrentClass(char* name) {
  strcpy(current_class, name);

  // Add class to symbol table if not already there
  if (LookupSymbol(name) == -1) {
    AddSymbol(name, name, CLASS_KIND);
  }
}

// Get the current class name
char* GetCurrentClass() { return current_class; }

// Check if a method or field exists in a class
int IsClassMember(char* className, char* memberName) {
  // First verify the class exists
  if (!IsClass(className)) {
    return 0;
  }

  // Look for members with this name in the class's scope
  for (int i = 0; i < symbol_count; i++) {
    if ((symbol_table[i].kind == FIELD_KIND ||
         symbol_table[i].kind == SUBROUTINE_KIND) &&
        strcmp(symbol_table[i].class_name, className) == 0 &&
        strcmp(symbol_table[i].name, memberName) == 0) {
      return 1;
    }
  }

  return 0;
}