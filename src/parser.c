#include <stdio.h>  
#include <stdlib.h>
#include <string.h>

#include "lexer.h"
#include "parser.h"
#include "symbols.h"

// Adding external reference to the global current_pass variable
extern int current_pass;
extern Symbol symbol_table[MAX_SYMBOLS];
extern int symbol_count;
extern int current_scope;
extern int scope_start[MAX_SCOPE_DEPTH];
extern KindCounter kind_counters[MAX_SCOPE_DEPTH];


#define LABEL_LEN 64
typedef enum { ADD_OP, SUB_OP, EQ_OP, GT_OP, LT_OP, AND_OP, OR_OP } VmBinOp;
typedef enum { NEG_OP, NOT_OP } VmUnaryOp;
typedef enum { TRUE_K, FALSE_K, NULL_K, THIS_K } VmKeywordConst;
static int label_counter = 0;
static char current_subroutine_full_name[512] = "";
static char current_subroutine_type_str[32] = "";
static FILE* vm_output_file = NULL;
void Emit(const char* vmcode) {
  if (current_pass == 2 && vm_output_file != NULL) {

    fprintf(vm_output_file, "%s\n", vmcode);
    fflush(vm_output_file);  
  } else {

  }
}  
static void EmitPush(const char* segment, int index);
static void EmitPop(const char* segment, int index);
static void EmitArithmetic(VmBinOp command);
static void EmitBinaryOp(VmBinOp command);
static void EmitUnaryOp(VmUnaryOp command);
static void EmitLabel(const char* label);
static void EmitGoto(const char* label);
static void EmitIfGoto(const char* label);
static void EmitCall(const char* functionName, int numArgs);
static void EmitReturn();
static void EmitFunctionCommand(const char* functionName, int numLocals);
static void EmitConstructorSetup(int numFields);
static void EmitMethodSetup();
static void EmitKeywordConstant(VmKeywordConst k);
static void EmitStringLiteral(const char* str);
static void GetNewLabel(char* label_buffer, const char* prefix);
static void ResetLabelCounter();
static const char* KindToSegment(SymbolKind kind);
static int StartVmOutput(const char* jack_file_path);
static void StopVmOutput();

static int StartVmOutput(const char* jack_file_path) {
  char vm_file_path[512];
  char* dot;
  const char* last_slash = strrchr(jack_file_path, '/');
  const char* last_backslash = strrchr(jack_file_path, '\\');
  const char* filename_start = jack_file_path;
  if (last_slash != NULL &&
      (last_backslash == NULL || last_slash > last_backslash)) {
    filename_start = last_slash + 1;
    strncpy(vm_file_path, jack_file_path, last_slash - jack_file_path + 1);
    vm_file_path[last_slash - jack_file_path + 1] = '\0';
  } else if (last_backslash != NULL) {
    filename_start = last_backslash + 1;
    strncpy(vm_file_path, jack_file_path, last_backslash - jack_file_path + 1);
    vm_file_path[last_backslash - jack_file_path + 1] = '\0';
  } else {
    vm_file_path[0] = '\0';
  }
  char filename_only[256];
  strcpy(filename_only, filename_start);
  dot = strrchr(filename_only, '.');
  if (dot != NULL && strcmp(dot, ".jack") == 0) {
    *dot = '\0';
  }
  strcat(vm_file_path, filename_only);
  strcat(vm_file_path, ".vm");
  if (vm_output_file != NULL) {
    fclose(vm_output_file);
    vm_output_file = NULL;
  }
  vm_output_file = fopen(vm_file_path, "w");
  if (vm_output_file == NULL) {
    perror("Error opening VM output file");
    fprintf(stderr, " -> Failed to open: %s\n", vm_file_path);
    return 0;
  }
  return 1;
}
static void StopVmOutput() {
  if (vm_output_file != NULL) {
    fflush(vm_output_file);
    fclose(vm_output_file);
    vm_output_file = NULL;
  }
}
static void ResetLabelCounter() { label_counter = 0; }
static void GetNewLabel(char* label_buffer, const char* prefix) {
  snprintf(label_buffer, LABEL_LEN, "%s%d", prefix, label_counter++);
}
static const char* KindToSegment(SymbolKind kind) {
  switch (kind) {
    case STATIC_KIND:
      return "static";
    case FIELD_KIND:
      return "this";
    case ARG_KIND:
      return "argument";
    case VAR_KIND:
      return "local";
    default:
      return "unknown";
  }
}
static void EmitPush(const char* segment, int index) {
  if (strcmp(segment, "unknown") == 0 || index < 0) return;
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "push %s %d", segment, index);
  Emit(buffer);
}
static void EmitPop(const char* segment, int index) {
  if (strcmp(segment, "unknown") == 0 || index < 0) return;
  char buffer[100];
  snprintf(buffer, sizeof(buffer), "pop %s %d", segment, index);
  Emit(buffer);
}
static void EmitArithmetic(VmBinOp command) {
  switch (command) {
    case ADD_OP:
      Emit("add");
      break;
    case SUB_OP:
      Emit("sub");
      break;
    default:
      break;
  }
}
static void EmitBinaryOp(VmBinOp command) {
  switch (command) {
    case EQ_OP:
      Emit("eq");
      break;
    case GT_OP:
      Emit("gt");
      break;
    case LT_OP:
      Emit("lt");
      break;
    case AND_OP:
      Emit("and");
      break;
    case OR_OP:
      Emit("or");
      break;
    default:
      break;
  }
}
static void EmitUnaryOp(VmUnaryOp command) {
  switch (command) {
    case NEG_OP:
      Emit("neg");
      break;
    case NOT_OP:
      Emit("not");
      break;
    default:
      break;
  }
}
static void EmitLabel(const char* label) {
  char buffer[LABEL_LEN + 10];
  snprintf(buffer, sizeof(buffer), "label %s", label);
  Emit(buffer);
}
static void EmitGoto(const char* label) {
  char buffer[LABEL_LEN + 10];
  snprintf(buffer, sizeof(buffer), "goto %s", label);
  Emit(buffer);
}
static void EmitIfGoto(const char* label) {
  char buffer[LABEL_LEN + 15];
  snprintf(buffer, sizeof(buffer), "if-goto %s", label);
  Emit(buffer);
}
static void EmitCall(const char* functionName, int numArgs) {
  char buffer[512 + 20];
  snprintf(buffer, sizeof(buffer), "call %s %d", functionName, numArgs);
  Emit(buffer); 
}
static void EmitReturn() { Emit("return"); }
static void EmitFunctionCommand(const char* functionName, int numLocals) {
  char buffer[512 + 25];
  snprintf(buffer, sizeof(buffer), "function %s %d", functionName, numLocals);
  Emit(buffer);
}
static void EmitConstructorSetup(int numFields) {
  if (numFields < 0) numFields = 0;
  EmitPush("constant", numFields);
  EmitCall("Memory.alloc", 1);
  EmitPop("pointer", 0);
}
static void EmitMethodSetup() {
  EmitPush("argument", 0);
  EmitPop("pointer", 0);
}
static void EmitKeywordConstant(VmKeywordConst k) {
  switch (k) {
    case TRUE_K:
      EmitPush("constant", 0);
      EmitUnaryOp(NOT_OP);
      break;
    case FALSE_K:
    case NULL_K:
      EmitPush("constant", 0);
      break;
    case THIS_K:
      EmitPush("pointer", 0);
      break;
  }
}
static void EmitStringLiteral(const char* str) {
  int len = strlen(str);
  EmitPush("constant", len);
  EmitCall("String.new", 1);
  for (int i = 0; i < len; i++) {
    EmitPush("constant", (int)str[i]);
    EmitCall("String.appendChar", 2);
  }
}


static int RecalculateSymbolCount(SymbolKind kind, int scopeLevel) {
  int count = 0;
  extern Symbol symbol_table[];  
  extern int symbol_count;
  char currentClassName[256];                   
  strcpy(currentClassName, GetCurrentClass());  



  for (int i = 0; i < symbol_count; i++) {
    if (symbol_table[i].scope_level == scopeLevel &&
        symbol_table[i].kind == kind) {

      if (scopeLevel ==
          1) {  
        if (strlen(currentClassName) > 0 &&
            strcmp(symbol_table[i].class_name, currentClassName) == 0) {
          count++;
        }
      }
      else if (scopeLevel >
               1) {  
        if (kind == VAR_KIND || kind == ARG_KIND) {
        }
      }
    }
  }
  return count;
}

ParserInfo operand();
ParserInfo factor();
ParserInfo term();
ParserInfo arithmeticExpression();
ParserInfo relationalExpression();
ParserInfo returnStatemnt();
ParserInfo expression();
ParserInfo expressionList(int* argCount);
ParserInfo subroutineCall();
ParserInfo doStatement();
ParserInfo whileStatement();
ParserInfo ifStatement();
ParserInfo letStatemnt();
ParserInfo varDeclarStatement();
ParserInfo statement();
ParserInfo subroutineBody(const char* subroutineType);
ParserInfo paramList();
ParserInfo subroutineDeclar();
ParserInfo classVarDeclar();
ParserInfo type();
ParserInfo classDeclar();
ParserInfo memberDeclar();

ParserInfo classDeclar() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  if (!strcmp(t.lx, "class")) {
    t = GetNextToken();
    if (t.tp != ID) {
      pi.tk = t;
      pi.er = idExpected;
      return pi;
    }
    Token classNameToken = t;

    if (current_pass == 1) {

      int class_scope_level = 1;  
      int target_class_scope =
          current_scope + 1;  
      if (target_class_scope < MAX_SCOPE_DEPTH) { 

        kind_counters[target_class_scope].field_count = 0;
        kind_counters[target_class_scope].static_count = 0;
      } else {
        fprintf(stderr, "Error: Cannot reset counters for scope %d\n",
                target_class_scope);
      }
    }

    if (current_pass == 1) {
      EnterScope();  
      if (!AddSymbol(classNameToken.lx, classNameToken.lx, CLASS_KIND)) {
        pi.er = redecIdentifier;
        pi.tk = classNameToken;
        ExitScope();
        return pi;
      }
      SetCurrentClass(classNameToken.lx);
      MarkSymbolAsDefined(classNameToken.lx);
    } else {         
      EnterScope();  
      SetCurrentClass(classNameToken.lx);
      current_subroutine_full_name[0] = '\0';
      current_subroutine_type_str[0] = '\0';
      ResetLabelCounter();
    }

    t = GetNextToken();
    if (strcmp(t.lx, "{") != 0) {
      pi.tk = t;
      pi.er = openBraceExpected;
      ExitScope();
      return pi;
    }

    t = PeekNextToken();
    while (strcmp(t.lx, "}") && t.tp != EOFile && t.tp != ERR) {
      pi = memberDeclar();
      if (pi.er != none) {
        ExitScope();
        return pi;
      }
      t = PeekNextToken();
    }

    if (!strcmp(t.lx, "}")) {
      t = GetNextToken();  

      if (current_pass == 1) {
        int specificFieldCount = 0;
        int classScopeStartIndex =
            scope_start[current_scope];  
        for (int i = classScopeStartIndex; i < symbol_count; i++) {
          if (symbol_table[i].scope_level == current_scope &&
              symbol_table[i].kind == FIELD_KIND) {
            specificFieldCount++;
          }
        }

        int classIndex = -1;
        for (int i = 0; i < symbol_count; ++i) {
          if (symbol_table[i].kind == CLASS_KIND &&
              strcmp(symbol_table[i].name, classNameToken.lx) == 0) {
            classIndex = i;
            break;
          }
        }
        if (classIndex >= 0) {
          symbol_table[classIndex].field_count = specificFieldCount;

        } else {
          fprintf(
              stderr,
              "Error: Could not find class symbol %s to store field_count\n",
              classNameToken.lx);
        }
      }  

      ExitScope();  

      t = PeekNextToken();
      if (t.tp == EOFile || t.tp == ERR) return pi;  

    } else {  
      pi.tk = t;
      pi.er = closeBraceExpected;
      ExitScope();
      return pi;
    }
  } else {  
    pi.tk = t;
    pi.er = classExpected;
    return pi;
  }
  return pi;  
}

ParserInfo memberDeclar() {
  ParserInfo pi;
  pi.er = none;
  Token t = PeekNextToken();
  if (!strcmp(t.lx, "static") || !strcmp(t.lx, "field")) {
    pi = classVarDeclar();
  }  // Called when scope = 1
  else if (!strcmp(t.lx, "constructor") || !strcmp(t.lx, "function") ||
           !strcmp(t.lx, "method")) {
    pi = subroutineDeclar();
  }  // Enters scope 2 inside
  else {
    pi.tk = t;
    pi.er = memberDeclarErr;
    return pi;
  }
  if (pi.er != none) return pi;
  return pi;
}

ParserInfo classVarDeclar() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  SymbolKind kind;
  if (!strcmp(t.lx, "static"))
    kind = STATIC_KIND;
  else if (!strcmp(t.lx, "field"))
    kind = FIELD_KIND;
  else {
    pi.tk = t;
    pi.er = classVarErr;
    return pi;
  }
  char typee[256];
  Token typeToken = PeekNextToken();
  pi = type();
  if (pi.er != none) return pi;
  strcpy(typee, typeToken.lx);
  if (current_pass == 2) {
    if (strcmp(typee, "int") && strcmp(typee, "char") &&
        strcmp(typee, "boolean") && !IsClass(typee)) {
      pi.er = undecIdentifier;
      pi.tk = typeToken;
      return pi;
    }
  }
  do {
    t = GetNextToken();
    if (t.tp != ID) {
      pi.tk = t;
      pi.er = idExpected;
      return pi;
    }
    if (current_pass == 1) {
      if (!AddSymbol(t.lx, typee, kind)) {
        pi.er = redecIdentifier;
        pi.tk = t;
        return pi;
      }
      MarkSymbolAsDefined(t.lx);
    }
    t = PeekNextToken();
    if (!strcmp(t.lx, ",")) {
      GetNextToken();
    } else if (!strcmp(t.lx, ";")) {
      GetNextToken();
      break;
    } else {
      pi.tk = t;
      pi.er = semicolonExpected;
      return pi;
    }
  } while (1);
  return pi;
}

ParserInfo type() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  if (!strcmp(t.lx, "int") || !strcmp(t.lx, "char") ||
      !strcmp(t.lx, "boolean") || !strcmp(t.lx, "void"))
    return pi;
  else if (t.tp == ID)
    return pi;
  else {
    pi.tk = t;
    pi.er = illegalType;
  }
  return pi;
}

ParserInfo subroutineDeclar() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  char subroutineType[256];
  char returnType[256];
  Token subroutineKindToken = t;
  if (!strcmp(t.lx, "constructor") || !strcmp(t.lx, "function") ||
      !strcmp(t.lx, "method")) {
    strcpy(subroutineType, t.lx);
  } else {
    pi.tk = t;
    pi.er = subroutineDeclarErr;
    return pi;
  }
  t = PeekNextToken();
  Token returnTypeToken = t;
  if (!strcmp(t.lx, "void")) {
    t = GetNextToken();
    strcpy(returnType, "void");
  } else {
    pi = type();
    if (pi.er != none) return pi;
    strcpy(returnType, returnTypeToken.lx);
  }
  t = GetNextToken();
  if (t.tp != ID) {
    pi.tk = t;
    pi.er = idExpected;
    return pi;
  }
  Token subroutineNameToken = t;
  char subroutineNameStr[256];
  strcpy(subroutineNameStr, t.lx);
  char currentSubFullName[512];  
  sprintf(currentSubFullName, "%s.%s", GetCurrentClass(), subroutineNameStr);

  EnterScope();  
  if (current_pass == 1) {
    if (!AddSymbol(currentSubFullName, returnType, SUBROUTINE_KIND)) {
      pi.er = redecIdentifier;
      pi.tk = subroutineNameToken;
      ExitScope();
      return pi;
    }
    MarkSymbolAsDefined(currentSubFullName);
    if (!AddSymbol(subroutineNameStr, returnType, SUBROUTINE_KIND)) { 
    }
    MarkSymbolAsDefined(subroutineNameStr);
    if (!strcmp(subroutineType, "method")) {
      if (!AddSymbol("this", GetCurrentClass(), ARG_KIND)) {
        pi.er = redecIdentifier;
        pi.tk = subroutineKindToken;
        ExitScope();
        return pi;
      }
      MarkSymbolAsDefined("this");
    }
  } else {  
    snprintf(current_subroutine_full_name, sizeof(current_subroutine_full_name),
             "%s", currentSubFullName);
    strcpy(current_subroutine_type_str, subroutineType);
  }

  t = GetNextToken();
  if (strcmp(t.lx, "(") != 0) {
    pi.tk = t;
    pi.er = openParenExpected;
    ExitScope();
    return pi;
  }
  pi = paramList();
  if (pi.er != none) {
    ExitScope();
    return pi;
  }
  t = GetNextToken();
  if (strcmp(t.lx, ")") != 0) {
    pi.tk = t;
    pi.er = closeParenExpected;
    ExitScope();
    return pi;
  }

  pi = subroutineBody(subroutineType);
  if (pi.er != none) {
    ExitScope();
    return pi;
  }

  if (current_pass == 1) {
    int currentVarCount = GetCountOfKind(VAR_KIND);
    int subroutineIndex =
        LookupSymbol(currentSubFullName);  // Use name determined earlier
    if (subroutineIndex >= 0 && GetKind(subroutineIndex) == SUBROUTINE_KIND) {
      symbol_table[subroutineIndex].var_count = currentVarCount;
    } else {
      fprintf(stderr,
              "Error: Could not find subroutine symbol %s to store var_count\n",
              currentSubFullName);
    }
  }

  ExitScope();  // Exit subroutine scope AFTER storing the count in Pass 1

  if (current_pass == 2) {  // Clear global state after processing
    current_subroutine_full_name[0] = '\0';
    current_subroutine_type_str[0] = '\0';
  }
  return pi;
}

ParserInfo paramList() {
  ParserInfo pi;
  pi.er = none;
  Token t = PeekNextToken();
  if (!strcmp(t.lx, ")")) return pi;
  do {
    Token typeToken = PeekNextToken();
    if (strcmp(typeToken.lx, "int") != 0 &&
        strcmp(typeToken.lx, "char") != 0 &&
        strcmp(typeToken.lx, "boolean") != 0 &&
        typeToken.tp != ID) {
      pi.tk = typeToken;
      pi.er = closeParenExpected;
      return pi;
    }
    pi = type();
    if (pi.er != none) return pi;
    char paramType[256];
    strcpy(paramType, typeToken.lx);
    if (current_pass == 2) {
      if (strcmp(paramType, "int") && strcmp(paramType, "char") &&
          strcmp(paramType, "boolean") && !IsClass(paramType)) {
        pi.er = undecIdentifier;
        pi.tk = typeToken;
        return pi;
      }
    }
    t = GetNextToken();
    if (t.tp != ID) {
      pi.tk = t;
      pi.er = idExpected;
      return pi;
    }
    Token paramNameToken = t;
    if (current_pass == 1) {
      if (!AddSymbol(paramNameToken.lx, paramType, ARG_KIND)) {
        pi.er = redecIdentifier;
        pi.tk = paramNameToken;
        return pi;
      }
      MarkSymbolAsDefined(paramNameToken.lx);
    }
    t = PeekNextToken();
    if (!strcmp(t.lx, ",")) {
      GetNextToken();
    } else {
      break;
    }
  } while (1);
  return pi;
}

ParserInfo subroutineBody(const char* subroutineType) {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  if (strcmp(t.lx, "{") != 0) {
    pi.tk = t;
    pi.er = openBraceExpected;
    return pi;
  }

  // Parse var declarations (symbols added in Pass 1)
  t = PeekNextToken();
  while (!strcmp(t.lx, "var")) {
    pi = varDeclarStatement();
    if (pi.er != none) return pi;
    t = PeekNextToken();
  }

  if (current_pass == 2) {
    int nVars = 0; 

    int subroutineIndex = LookupSymbol(current_subroutine_full_name);
    if (subroutineIndex >= 0 && GetKind(subroutineIndex) == SUBROUTINE_KIND) {
      nVars = symbol_table[subroutineIndex].var_count;

    } else {
    }

    // Emit the function command using the retrieved count
    EmitFunctionCommand(current_subroutine_full_name, nVars);

    if (!strcmp(subroutineType, "constructor")) {
      int nFields = 0;  // Default
      char* currentClassName =
          GetCurrentClass();  // Get the name of the class we are in
      int classIndex = LookupSymbol(currentClassName);
      if (classIndex == -3) {  // Find actual index if marker returned
        for (int i = 0; i < symbol_count; ++i) {
          if (symbol_table[i].kind == CLASS_KIND &&
              strcmp(symbol_table[i].name, currentClassName) == 0) {
            classIndex = i;
            break;
          }
        }
      }

      if (classIndex >= 0 && GetKind(classIndex) == CLASS_KIND) {
        nFields = symbol_table[classIndex].field_count;
      } else {
        fprintf(stderr,
                "Error: Could not find class symbol %s to retrieve field_count "
                "in Pass 2\n",
                currentClassName);
      }

      EmitConstructorSetup(nFields);  // Use retrieved count
    } else if (!strcmp(subroutineType, "method")) {
      EmitMethodSetup();
    }
  }

  // Parse statements
  t = PeekNextToken();
  while (strcmp(t.lx, "}") && t.tp != EOFile && t.tp != ERR) {
    pi = statement();
    if (pi.er != none) return pi;
    t = PeekNextToken();
  }

  // Check for closing brace
  if (!strcmp(t.lx, "}")) {
    t = GetNextToken();
    return pi;
  } else {
    pi.tk = t;
    pi.er = closeBraceExpected;
    return pi;
  }
}
ParserInfo statement() {
  ParserInfo pi;
  pi.er = none;
  Token t = PeekNextToken();
  if (!strcmp(t.lx, "let")) {
    pi = letStatemnt();
  } else if (!strcmp(t.lx, "if")) {
    pi = ifStatement();
  } else if (!strcmp(t.lx, "while")) {
    pi = whileStatement();
  } else if (!strcmp(t.lx, "do")) {
    pi = doStatement();
  } else if (!strcmp(t.lx, "return")) {
    pi = returnStatemnt();
  } else {
    pi.tk = t;
    pi.er = syntaxError;
  }
  return pi;
}

ParserInfo varDeclarStatement() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  Token typeToken = PeekNextToken();
  pi = type();
  if (pi.er != none) return pi;
  char varType[256];
  strcpy(varType, typeToken.lx);
  if (current_pass == 2) {
    if (strcmp(varType, "int") && strcmp(varType, "char") &&
        strcmp(varType, "boolean") && !IsClass(varType)) {
      pi.er = undecIdentifier;
      pi.tk = typeToken;
      return pi;
    }
  }
  do {
    t = GetNextToken();
    if (t.tp != ID) {
      pi.tk = t;
      pi.er = idExpected;
      return pi;
    }
    if (current_pass == 1) {
      if (!AddSymbol(t.lx, varType, VAR_KIND)) {
        pi.er = redecIdentifier;
        pi.tk = t;
        return pi;
      }
      MarkSymbolAsDefined(t.lx);
    }
    t = PeekNextToken();
    if (!strcmp(t.lx, ",")) {
      GetNextToken();
    } else if (!strcmp(t.lx, ";")) {
      GetNextToken();
      break;
    } else {
      pi.tk = t;
      pi.er = semicolonExpected;
      return pi;
    }
  } while (1);
  return pi;
}

ParserInfo letStatemnt() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();  
  t = GetNextToken();        
  Token varNameToken = t;

  int symbol_index = -1;
  SymbolKind symbol_kind = NONE_KIND;
  const char* segment = NULL;
  int index_in_segment = -1;
  int isArrayAssign = 0;  

  t = PeekNextToken();
  if (!strcmp(t.lx, "[")) {  
    isArrayAssign = 1;
    GetNextToken();  

    if (current_pass == 2) {
      pi = expression();
      if (pi.er != none) return pi;  
      symbol_index = LookupSymbol(varNameToken.lx);
      if (symbol_index < 0) {
        pi.er = undecIdentifier;
        pi.tk = varNameToken;
        return pi;
      }
      symbol_kind = GetKind(symbol_index);
      if (symbol_kind != VAR_KIND && symbol_kind != ARG_KIND &&
          symbol_kind != STATIC_KIND && symbol_kind != FIELD_KIND) {
        pi.er = syntaxError;
        pi.tk = varNameToken;
        return pi;
      }
      segment = KindToSegment(symbol_kind);
      index_in_segment = GetIndex(symbol_index);
      EmitPush(segment, index_in_segment);  

      t = GetNextToken();
      if (strcmp(t.lx, "]") != 0) {
        pi.tk = t;
        pi.er = closeBracketExpected;
        return pi;
      }

      EmitArithmetic(ADD_OP);  
    } else {
      pi = expression();
      if (pi.er != none) return pi;
      t = GetNextToken();
      if (strcmp(t.lx, "]") != 0) {
        pi.tk = t;
        pi.er = closeBracketExpected;
        return pi;
      }
    }
    t = PeekNextToken();
  } else {
    if (current_pass == 2) {
      symbol_index = LookupSymbol(varNameToken.lx);
      if (symbol_index <= -1) {
        pi.er = undecIdentifier;
        pi.tk = varNameToken;
        return pi;
      }
      symbol_kind = GetKind(symbol_index);
      if (symbol_kind != VAR_KIND && symbol_kind != ARG_KIND &&
          symbol_kind != STATIC_KIND && symbol_kind != FIELD_KIND) {
        pi.er = syntaxError;
        pi.tk = varNameToken;
        return pi;
      }
      segment = KindToSegment(symbol_kind);
      index_in_segment = GetIndex(symbol_index);
    }
  }

  // Process '='
  if (strcmp(t.lx, "=") != 0) {
    pi.tk = t;
    pi.er = equalExpected;
    return pi;
  }
  GetNextToken();  // Consume '='

  
  pi = expression();
  if (pi.er != none) return pi;


  // Process ';'
  t = GetNextToken();
  if (strcmp(t.lx, ";") != 0) {
    pi.tk = t;
    pi.er = semicolonExpected;
    return pi;
  }

  if (current_pass == 2) {
    if (isArrayAssign) {
  
      EmitPop("temp", 0);     
      EmitPop("pointer", 1);  
      EmitPush("temp", 0);    
      EmitPop("that", 0);     
    } else {
      
      EmitPop(segment, index_in_segment);
    }
  }
  return pi;
}

ParserInfo ifStatement() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  char label_true[LABEL_LEN], label_false[LABEL_LEN], label_end[LABEL_LEN];
  if (current_pass == 2) {
    GetNewLabel(label_true, "IF_TRUE");
    GetNewLabel(label_false, "IF_FALSE");
    GetNewLabel(label_end, "IF_END");
  }
  t = GetNextToken();
  if (strcmp(t.lx, "(") != 0) {
    pi.tk = t;
    pi.er = openParenExpected;
    return pi;
  }
  pi = expression();
  if (pi.er != none) return pi;
  t = GetNextToken();
  if (strcmp(t.lx, ")") != 0) {
    pi.tk = t;
    pi.er = closeParenExpected;
    return pi;
  }
  if (current_pass == 2) {
    EmitIfGoto(label_true);
    EmitGoto(label_false);
    EmitLabel(label_true);
  } 
  t = GetNextToken();
  if (strcmp(t.lx, "{") != 0) {
    pi.tk = t;
    pi.er = openBraceExpected;
    return pi;
  }
  t = PeekNextToken();
  while (strcmp(t.lx, "}") && t.tp != EOFile && t.tp != ERR) {
    pi = statement();
    if (pi.er != none) return pi;
    t = PeekNextToken();
  }
  t = GetNextToken();
  if (strcmp(t.lx, "}") != 0) {
    pi.tk = t;
    pi.er = closeBraceExpected;
    return pi;
  }
  Token elseToken = PeekNextToken();
  int hasElse = (!strcmp(elseToken.lx, "else"));
  if (hasElse && current_pass == 2) EmitGoto(label_end);
  if (current_pass == 2) EmitLabel(label_false);
  if (hasElse) {
    GetNextToken();
    t = GetNextToken();
    if (strcmp(t.lx, "{") != 0) {
      pi.tk = t;
      pi.er = openBraceExpected;
      return pi;
    }
    t = PeekNextToken();
    while (strcmp(t.lx, "}") && t.tp != EOFile && t.tp != ERR) {
      pi = statement();
      if (pi.er != none) return pi;
      t = PeekNextToken();
    }
    t = GetNextToken();
    if (strcmp(t.lx, "}") != 0) {
      pi.tk = t;
      pi.er = closeBraceExpected;
      return pi;
    }
    if (current_pass == 2) EmitLabel(label_end);
  }  // If no else, label_false is the effective end
  return pi;
}

ParserInfo whileStatement() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  char label_exp[LABEL_LEN], label_end[LABEL_LEN];
  if (current_pass == 2) {
    GetNewLabel(label_exp, "WHILE_EXP");
    GetNewLabel(label_end, "WHILE_END");
    EmitLabel(label_exp);
  }
  t = GetNextToken();
  if (strcmp(t.lx, "(") != 0) {
    pi.tk = t;
    pi.er = openParenExpected;
    return pi;
  }
  pi = expression();
  if (pi.er != none) return pi;
  t = GetNextToken();
  if (strcmp(t.lx, ")") != 0) {
    pi.tk = t;
    pi.er = closeParenExpected;
    return pi;
  }
  if (current_pass == 2) {
    EmitUnaryOp(NOT_OP);
    EmitIfGoto(label_end);
  }
  t = GetNextToken();
  if (strcmp(t.lx, "{") != 0) {
    pi.tk = t;
    pi.er = openBraceExpected;
    return pi;
  }
  t = PeekNextToken();
  while (strcmp(t.lx, "}") && t.tp != EOFile && t.tp != ERR) {
    pi = statement();
    if (pi.er != none) return pi;
    t = PeekNextToken();
  }
  t = GetNextToken();
  if (strcmp(t.lx, "}") != 0) {
    pi.tk = t;
    pi.er = closeBraceExpected;
    return pi;
  }
  if (current_pass == 2) {
    EmitGoto(label_exp);
    EmitLabel(label_end);
  }
  return pi;
}

ParserInfo doStatement() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  pi = subroutineCall();
  if (pi.er != none) return pi;
  t = GetNextToken();
  if (strcmp(t.lx, ";") != 0) {
    pi.tk = t;
    pi.er = semicolonExpected;
    return pi;
  }
  if (current_pass == 2) EmitPop("temp", 0);
  return pi;
}

ParserInfo subroutineCall() {
  ParserInfo pi;
  pi.er = none;
  Token firstToken = GetNextToken();
  if (firstToken.tp != ID) {
    pi.tk = firstToken;
    pi.er = idExpected;
    return pi;
  }
  char name1[256];
  strcpy(name1, firstToken.lx);
  char name2[256] = "";
  char callTargetName[512];
  int nArgs = 0;         
  int isMethodCall = 0;  
  int baseIdx = -99;
  SymbolKind baseKind = NONE_KIND;
  const char* baseSegment = NULL;
  int baseIndexInSegment = -1;
  char* baseType = NULL;
  Token lookahead = PeekNextToken();  
  if (!strcmp(lookahead.lx, ".")) {      
    GetNextToken();                      
    Token memberToken = GetNextToken();  
    if (memberToken.tp != ID) {
      pi.tk = memberToken;
      pi.er = idExpected;
      return pi;
    }
    strcpy(name2, memberToken.lx);

    if (current_pass == 2) {
      isMethodCall = 0;  
      baseIdx = LookupSymbol(name1);
     
      if (baseIdx >=
          0) {  
        isMethodCall = 1;             
        baseType = GetType(baseIdx);  
        if (!baseType) {
          fprintf(stderr,
                  "Error: Could not get type for symbol '%s' index %d\n", name1,
                  baseIdx);
          pi.er = undecIdentifier;
          pi.tk = firstToken;
          return pi; 
        }
        snprintf(callTargetName, sizeof(callTargetName), "%s.%s", baseType,
                 name2);
        baseKind = GetKind(baseIdx);
        baseSegment = KindToSegment(baseKind);
        baseIndexInSegment = GetIndex(baseIdx);
        EmitPush(baseSegment, baseIndexInSegment);  
      } else if (baseIdx == -3 || IsClass(name1)) {  

        isMethodCall = 0;  // Ensure flag is 0
        snprintf(callTargetName, sizeof(callTargetName), "%s.%s", name1, name2);
       
      } else {  

        pi.er = undecIdentifier;
        pi.tk = firstToken;
        return pi;
      }
      

    } else {  
      baseType = GetSymbolType(name1);  
      if (baseType)
        sprintf(callTargetName, "%s.%s", baseType, name2);
      else
        sprintf(callTargetName, "%s.%s", name1,
                name2);  // Fallback if type unknown in Pass 1
    }
  } else if (!strcmp(lookahead.lx, "(")) {  
    strcpy(name2, name1);
    if (current_pass == 2) {
      char* currentClassName = GetCurrentClass();
      if (strlen(currentClassName) ==
          0) {  
        pi.er = syntaxError;
        pi.tk = firstToken;
        return pi;
      }
      snprintf(callTargetName, sizeof(callTargetName), "%s.%s",
               currentClassName, name1);
      isMethodCall = 1;        
      EmitPush("pointer", 0);  
    } else {                   
      char* currentClassName = GetCurrentClass();
      if (strlen(currentClassName) > 0)
        sprintf(callTargetName, "%s.%s", currentClassName, name1);
      else
        strcpy(callTargetName, name1);
    }
  } else {  
    pi.tk = lookahead;
    pi.er = syntaxError;
    return pi;
  }

  Token paren = GetNextToken();
  if (strcmp(paren.lx, "(") != 0) {
    pi.tk = paren;
    pi.er = openParenExpected;
    return pi;
  }
  nArgs = 0;
  pi = expressionList(&nArgs);
  if (pi.er != none) return pi;
  paren = GetNextToken();
  if (strcmp(paren.lx, ")") != 0) {
    pi.tk = paren;
    pi.er = closeParenExpected;
    return pi;
  }

  
  if (current_pass == 2) {
   

    int totalArgs = nArgs + (isMethodCall ? 1 : 0);

    EmitCall(callTargetName, totalArgs);
  }
  
  return pi;  
}

ParserInfo expressionList(int* argCount) {
  ParserInfo pi;
  pi.er = none;
  if (current_pass == 2) *argCount = 0;
  Token t = PeekNextToken();
  if (!strcmp(t.lx, ")")) return pi;
  do {
    pi = expression();
    if (pi.er != none) return pi;
    if (current_pass == 2) (*argCount)++;
    t = PeekNextToken();
    if (!strcmp(t.lx, ",")) {
      GetNextToken();
    } else {
      break;
    }
  } while (1);
  return pi;
}

ParserInfo returnStatemnt() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();
  t = PeekNextToken();
  if (!strcmp(t.lx, ";")) {
    GetNextToken();
    if (current_pass == 2) {
      EmitPush("constant", 0);
      EmitReturn();
    }
  } else {
    if (!strcmp(t.lx, "}")) {
      pi.tk = t;
      pi.er = semicolonExpected;
      return pi;
    }
    pi = expression();
    if (pi.er != none) return pi;
    t = GetNextToken();
    if (strcmp(t.lx, ";") != 0) {
      pi.tk = t;
      pi.er = semicolonExpected;
      return pi;
    }
    if (current_pass == 2) EmitReturn();
  }
  return pi;
}

ParserInfo expression() {
  ParserInfo pi;
  pi.er = none;
  pi = relationalExpression();
  if (pi.er != none) return pi;
  Token t = PeekNextToken();
  while ((!strcmp(t.lx, "&") || !strcmp(t.lx, "|"))) {
    Token opToken = GetNextToken();
    pi = relationalExpression();
    if (pi.er != none) return pi;
    if (current_pass == 2) {
      if (!strcmp(opToken.lx, "&"))
        EmitBinaryOp(AND_OP);
      else
        EmitBinaryOp(OR_OP);
    }
    t = PeekNextToken();
  }
  return pi;
}

ParserInfo relationalExpression() {
  ParserInfo pi;
  pi.er = none;
  pi = arithmeticExpression();
  if (pi.er != none) return pi;
  Token t = PeekNextToken();
  while ((!strcmp(t.lx, "<") || !strcmp(t.lx, ">") || !strcmp(t.lx, "="))) {
    Token opToken = GetNextToken();
    pi = arithmeticExpression();
    if (pi.er != none) return pi;
    if (current_pass == 2) {
      if (!strcmp(opToken.lx, "<"))
        EmitBinaryOp(LT_OP);
      else if (!strcmp(opToken.lx, ">"))
        EmitBinaryOp(GT_OP);
      else
        EmitBinaryOp(EQ_OP);
    }
    t = PeekNextToken();
  }
  return pi;
}

ParserInfo arithmeticExpression() {
  ParserInfo pi;
  pi.er = none;
  pi = term();
  if (pi.er != none) return pi;
  Token t = PeekNextToken();
  while ((!strcmp(t.lx, "+") || !strcmp(t.lx, "-"))) {
    Token opToken = GetNextToken();
    pi = term();
    if (pi.er != none) return pi;
    if (current_pass == 2) {
      if (!strcmp(opToken.lx, "+"))
        EmitArithmetic(ADD_OP);
      else
        EmitArithmetic(SUB_OP);
    }
    t = PeekNextToken();
  }
  return pi;
}

ParserInfo term() {
  ParserInfo pi;
  pi.er = none;
  pi = factor();
  if (pi.er != none) return pi;
  Token t = PeekNextToken();
  while ((!strcmp(t.lx, "*") || !strcmp(t.lx, "/"))) {
    Token opToken = GetNextToken();
    pi = factor();
    if (pi.er != none) return pi;
    if (current_pass == 2) {
      if (!strcmp(opToken.lx, "*"))
        EmitCall("Math.multiply", 2);
      else
        EmitCall("Math.divide", 2);
    }
    t = PeekNextToken();
  }
  return pi;
}

ParserInfo factor() {
  ParserInfo pi;
  pi.er = none;
  Token t = PeekNextToken();
  Token unaryOpToken;
  int isUnary = 0;
  if (!strcmp(t.lx, "-") || !strcmp(t.lx, "~")) {
    isUnary = 1;
    unaryOpToken = GetNextToken();
    pi = operand();
    if (pi.er != none) return pi;
    if (current_pass == 2) {
      if (!strcmp(unaryOpToken.lx, "-"))
        EmitUnaryOp(NEG_OP);
      else
        EmitUnaryOp(NOT_OP);
    }
  } else if (t.tp == INT || t.tp == ID || t.tp == STRING ||
             !strcmp(t.lx, "(") || !strcmp(t.lx, "false") ||
             !strcmp(t.lx, "null") || !strcmp(t.lx, "true") ||
             !strcmp(t.lx, "this")) {
    pi = operand();
    if (pi.er != none) return pi;
  } else {
    pi.tk = t;
    pi.er = syntaxError;
    return pi;
  }
  return pi;
}


ParserInfo operand() {
  ParserInfo pi;
  pi.er = none;
  Token t = GetNextToken();  

  if (t.tp == INT) {
    if (current_pass == 2) EmitPush("constant", atoi(t.lx));
    return pi;
  } else if (t.tp == STRING) {
    if (current_pass == 2) EmitStringLiteral(t.lx);
    return pi;
  } else if (t.tp == RESWORD) {
    if (!strcmp(t.lx, "true")) {
      if (current_pass == 2) EmitKeywordConstant(TRUE_K);
    } else if (!strcmp(t.lx, "false")) {
      if (current_pass == 2) EmitKeywordConstant(FALSE_K);
    } else if (!strcmp(t.lx, "null")) {
      if (current_pass == 2) EmitKeywordConstant(NULL_K);
    } else if (!strcmp(t.lx, "this")) {
      if (current_pass == 2) EmitKeywordConstant(THIS_K);
    }
    return pi;
  }
  else if (!strcmp(t.lx, "(")) {
    pi = expression();
    if (pi.er != none) return pi;
    Token closeParen = GetNextToken();
    if (strcmp(closeParen.lx, ")") != 0) {
      pi.er = closeParenExpected;
      pi.tk = closeParen; 
    }
    return pi;
  }
  else if (t.tp == ID) {
    Token nameToken = t;           
    Token next = PeekNextToken();  

    if (!strcmp(next.lx, "[")) {
      GetNextToken();  
      int base_symbol_index = -1;
      SymbolKind base_kind = NONE_KIND;
      const char* base_segment = "unknown";
      int base_index_in_segment = -1;
      pi = expression();
      if (pi.er != none) return pi;

      if (current_pass == 2) {
        base_symbol_index = LookupSymbol(nameToken.lx);
        if (base_symbol_index < 0) {
          pi.er = undecIdentifier;
          pi.tk = nameToken;
          return pi;
        } 
        base_kind = GetKind(base_symbol_index);
        if (base_kind != VAR_KIND && base_kind != ARG_KIND &&
            base_kind != STATIC_KIND && base_kind != FIELD_KIND) {
          pi.er = syntaxError;
          pi.tk = nameToken;
          return pi;
        }  
        base_segment = KindToSegment(base_kind);
        base_index_in_segment = GetIndex(base_symbol_index);

        EmitPush(base_segment, base_index_in_segment);

      }

      Token closeBracket = GetNextToken();
      if (strcmp(closeBracket.lx, "]") != 0) {
        pi.er = closeBracketExpected;
        pi.tk = closeBracket; 
        return pi;
      } 

      if (current_pass == 2) {
        EmitArithmetic(ADD_OP);

        EmitPop("pointer", 1);

        EmitPush("that", 0);
      }
      return pi;  
    }

    else if (!strcmp(next.lx, ".") || !strcmp(next.lx, "(")) {
      char name1[256];
      strcpy(name1, nameToken.lx);
      char name2[256] = "";
      char callTargetName[512] = ""; 
      int nArgs = 0;
      int isMethodCall = 0;
      int baseIdx = -99;
      SymbolKind baseKind = NONE_KIND;
      const char* baseSegment = NULL;
      int baseIndexInSegment = -1;
      char* baseType = NULL;

      if (!strcmp(next.lx, ".")) {           
        GetNextToken();                    
        Token memberToken = GetNextToken();  
        if (memberToken.tp != ID) {
          pi.tk = memberToken;
          pi.er = idExpected;
          return pi;
        }
        strcpy(name2, memberToken.lx);

        if (current_pass == 2) {
          isMethodCall = 0;  // Default
          baseIdx = LookupSymbol(name1);
          if (baseIdx >= 0) {
            isMethodCall = 1;
            baseType = GetType(baseIdx);
            if (!baseType) { 
              pi.er = undecIdentifier;
              pi.tk = nameToken;
              return pi;
            }
            snprintf(callTargetName, sizeof(callTargetName), "%s.%s", baseType,
                     name2);
            baseKind = GetKind(baseIdx);
            baseSegment = KindToSegment(baseKind);
            baseIndexInSegment = GetIndex(baseIdx);
            EmitPush(baseSegment, baseIndexInSegment);
          } else if (baseIdx == -3) {
            isMethodCall = 0;
            snprintf(callTargetName, sizeof(callTargetName), "%s.%s", name1,
                     name2);
          } else {
            pi.er = undecIdentifier;
            pi.tk = nameToken;
            return pi;
          }
        } else {
          baseType = GetSymbolType(name1);
          if (baseType)
            sprintf(callTargetName, "%s.%s", baseType, name2);
          else
            sprintf(callTargetName, "%s.%s", name1, name2);
        }
      } else {  
        strcpy(name2, name1);
        if (current_pass == 2) {
          char* currentClassName = GetCurrentClass();
          if (strlen(currentClassName) == 0) {
            pi.er = syntaxError;
            pi.tk = nameToken;
            return pi;
          }
          snprintf(callTargetName, sizeof(callTargetName), "%s.%s",
                   currentClassName, name1);
          isMethodCall = 1;
          EmitPush("pointer", 0);
        } else {
          char* currentClassName = GetCurrentClass();
          if (strlen(currentClassName) > 0)
            sprintf(callTargetName, "%s.%s", currentClassName, name1);
          else
            strcpy(callTargetName, name1);
        }
      }

      Token paren = GetNextToken();
      if (strcmp(paren.lx, "(") != 0) {
        pi.tk = paren;
        pi.er = openParenExpected;
        return pi;
      }
      nArgs = 0;
      pi = expressionList(&nArgs);
      if (pi.er != none) return pi;
      paren = GetNextToken();
      if (strcmp(paren.lx, ")") != 0) {
        pi.tk = paren;
        pi.er = closeParenExpected;
        return pi;
      }

      if (current_pass == 2) {
        int totalArgs = nArgs + (isMethodCall ? 1 : 0);
        EmitCall(callTargetName, totalArgs);
      }
      return pi;
    }

    else {
      int index = -1;
      if (current_pass == 2) {
        index = LookupSymbol(nameToken.lx);
        if (index <= -1) {
          pi.er = undecIdentifier;
          pi.tk = nameToken;
          return pi;
        }
        if (index == -2) {
          EmitPush("pointer", 0);
        } else {
          SymbolKind kind = GetKind(index);
          const char* segment = KindToSegment(kind);
          int index_in_segment = GetIndex(index);
          EmitPush(segment, index_in_segment);
        }
      }
      return pi;
    }
  } 

  pi.er = syntaxError;
  pi.tk = t;
  return pi;  
}

int InitParser(char* file_name) {
  if (!InitLexer(file_name)) {
    return 0;
  }
  if (current_pass == 2) {
    if (!StartVmOutput(file_name)) {
      StopLexer();
      return 0;
    }
  }
  return 1;
}
int StopParser() {
  if (current_pass == 2) {
    StopVmOutput();
  }
  StopLexer();
  return 1;
}

ParserInfo Parse() {
  ParserInfo pi;
  pi.er = none;
  Token t = PeekNextToken();
  if (t.tp == ERR) {
    pi.er = lexerErr;
    pi.tk = t;
    return pi;
  }
  if (t.tp == EOFile) {
    pi.tk = t;
    return pi;
  }
  pi = classDeclar();
  if (pi.er == none) {
    t = PeekNextToken();
    if (t.tp != EOFile && t.tp != ERR) { 
    } else if (t.tp == EOFile)
      GetNextToken();
  }
  return pi;
}

