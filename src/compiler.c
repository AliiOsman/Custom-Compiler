#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "compiler.h"
#include "lexer.h"
#include "parser.h"
#include "symbols.h"

void PrintError(ParserInfo pn);
extern int current_pass;

int InitCompiler() {
  if (current_pass == 1) {
    InitSymbolTable();
  }

  current_pass = 1;

  return 1;
}

int isJackFile(char* filename) {
  char* ext = strrchr(filename, '.');
  return ext && strcmp(ext, ".jack") == 0;
}

void buildFilePath(char* path, const char* dir, const char* file) {
  strcpy(path, dir);
  if (dir[strlen(dir) - 1] != '/' && dir[strlen(dir) - 1] != '\\')
    strcat(path, "/");
  strcat(path, file);
}

ParserInfo compile(char* dir_name) {
  DIR* dir;
  struct dirent* entry;
  ParserInfo result = {.er = none};

  dir = opendir(dir_name);
  if (!dir) {
    strcpy(result.tk.lx, "Cannot open directory");
    return result;
  }

  if (current_pass == 1) {
    InitSymbolTable();

    EnterScope();  // Global scope
  }

  if (current_pass == 1) {

    while ((entry = readdir(dir))) {
      if (isJackFile(entry->d_name)) {
        char className[256];
        strncpy(className, entry->d_name, strlen(entry->d_name) - 5);
        className[strlen(entry->d_name) - 5] = '\0';
        AddSymbol(className, className, CLASS_KIND);
      }
    }

    closedir(dir);

    dir = opendir(dir_name);
    if (!dir) {
      strcpy(result.tk.lx, "Cannot reopen directory");
      return result;
    }

    while ((entry = readdir(dir))) {
      if (isJackFile(entry->d_name)) {
        char filepath[512], className[256];
        buildFilePath(filepath, dir_name, entry->d_name);
        strncpy(className, entry->d_name, strlen(entry->d_name) - 5);
        className[strlen(entry->d_name) - 5] = '\0';

        SetCurrentClass(className);

        InitParser(filepath);

        ParserInfo parseResult = Parse();

        if (parseResult.er != none) {
          closedir(dir);
          StopParser();
          return parseResult;
        }

        StopParser();
      }
    }

    closedir(dir);


    // Switch to pass 2
    current_pass = 2;
  }

  // Second pass: Check semantics
  if (current_pass == 2) {

    dir = opendir(dir_name);
    if (!dir) {
      strcpy(result.tk.lx, "Cannot reopen directory for pass 2");
      return result;
    }

    // Process each file again
    while ((entry = readdir(dir))) {
      if (isJackFile(entry->d_name)) {
        char filepath[512], className[256];
        buildFilePath(filepath, dir_name, entry->d_name);
        strncpy(className, entry->d_name, strlen(entry->d_name) - 5);
        className[strlen(entry->d_name) - 5] = '\0';

        SetCurrentClass(className);

        InitParser(filepath);

        ParserInfo parseResult = Parse();

        if (parseResult.er != none) {
          closedir(dir);
          StopParser();
          return parseResult;
        }

        StopParser();
      }
    }

    closedir(dir);
  }

  return result;
}

int StopCompiler() {
  if (current_pass == 2) {
    CleanupSymbolTable();
  }
  return 1;
}