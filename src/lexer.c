/************************************************************************
University of Leeds
School of Computing
COMP2932- Compiler Design and Construction
Lexer Module

I confirm that the following code has been developed and written by me and it is entirely the result of my own work.
I also confirm that I have not copied any parts of this program from another person or any other source or facilitated someone to copy this program from me.
I confirm that I will not publish the program online or share it with anyone without permission of the module leader.

Student Name: Ali Hesham Osman
Student ID: 201765126
Email: sc23ao@leeds.ac.uk
Date Work Commenced: 19/02/2025
*************************************************************************/


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

#define NUM_KEYWORDS 21

// YOU CAN ADD YOUR OWN FUNCTIONS, DECLARATIONS AND VARIABLES HERE
const char* keywords[] = { "class", "constructor", "function", "method", "field", "static", "var", "int", "char", "boolean", "void", "true", "false", "null", "this", "let", "do", "if", "else", "while", "return" };

FILE* source_file = NULL;
char current_file_name[32];
int current_line = 1;
int token_ready = 0;
Token current_token;
int unclosed_comment_error = 0;

int IsKeyword(const char* str) {
  for (int i = 0; i < NUM_KEYWORDS; i++) {
      if (strcmp(keywords[i], str) == 0) {
          return 1;
      }
  }
  return 0;
}
// IMPLEMENT THE FOLLOWING functions
//***********************************
// Initialise the lexer to read from source file
// file_name is the name of the source file
// This requires opening the file and making any necessary initialisations of the lexer
// If an error occurs, the function should return 0
// if everything goes well the function should return 1
int InitLexer (char* file_name) {
    source_file = fopen(file_name, "r");
    if (!source_file) {
      return 0;
    }
    strncpy(current_file_name, file_name, sizeof(current_file_name) - 1);
    current_file_name[sizeof(current_file_name) - 1] = '\0';
    current_line = 1;
    token_ready = 0;
    return 1;
}

int SkipWhitespaceAndComments() {
  int c;
  while ((c = fgetc(source_file)) != EOF) {
      if (isspace(c)) {
          if (c == '\n') current_line++;
          continue;
      } else if (c == '/') {  // Potential comment
          int next_char = fgetc(source_file);
          if (next_char == '/') {  // Single-line comment
              while ((c = fgetc(source_file)) != EOF && c != '\n');
              if (c == '\n') current_line++;
              if (c == EOF) {  // EOF inside a single-line comment
                  // Return EOF and let BuildToken handle the error
                  return EOF;
              } 
          } else if (next_char == '*') {  // Multi-line comment
              int prev_char = 0;
              while ((c = fgetc(source_file)) != EOF) {
                  if (c == '\n') current_line++;
                  if (prev_char == '*' && c == '/') {
                      break;  // Found the closing "*/"
                      //
                      //
                      //could be here because there is no recurssive call to SkipWhitespaceAndComments
                  }
                  prev_char = c;
              }
              if (c == EOF) {  // EOF inside a multi-line comment
                  // Return EOF and let BuildToken handle the error
                  unclosed_comment_error = 1;
                  return EOF;
              }
          } else {  // Not a comment
              ungetc(next_char, source_file);
              return c;
          }
      } else {  // Non-whitespace or non-comment character
          return c;
      }
  }
  return EOF;  // End of file
}
Token BuildToken() {
  Token t;
  t.tp = ERR;
  t.ln = current_line;
  strncpy(t.fl, current_file_name, sizeof(t.fl) - 1);
  t.fl[sizeof(t.fl) - 1] = '\0';

  int c = SkipWhitespaceAndComments();
  if (c == EOF) {
      if (unclosed_comment_error ==1) {
            unclosed_comment_error = 0;
          // EOF in comment error
          t.tp = ERR;
          t.ln = current_line;
          t.ec = EofInCom; 
          snprintf(t.lx, 128, "Error: unexpected eof in comment");
      } else {
          t.tp = EOFile;
          t.ln = current_line;
      }
      return t;
  }

  char token_str[128];
  int i = 0;

  if (isalpha(c) || c == '_') {  // Identifier or keyword
      while (isalnum(c) || c == '_') {
          if (i < 128 - 1) token_str[i++] = c;
          c = fgetc(source_file);
      }
      ungetc(c, source_file);
      token_str[i] = '\0';

      if (IsKeyword(token_str)) {
          t.tp = RESWORD;
      } else {
          t.tp = ID;
      }
      strcpy(t.lx, token_str);

  } else if (isdigit(c)) {  // Integer
      while (isdigit(c)) {
          if (i < 128 - 1) token_str[i++] = c;
          c = fgetc(source_file);
      }
      ungetc(c, source_file);
      token_str[i] = '\0';
      t.tp = INT;
      strcpy(t.lx, token_str);

  } else if (c == '"') {  // String literal
      c = fgetc(source_file);
      while (c != '"' && c != EOF) {
          if (c == '\n') {  // New line inside string
              t.tp = ERR;
              t.ec = NewLnInStr;
              strcpy(t.lx, "Error: new line in string constant");
              return t;
          }
          if (i < 128 - 1) token_str[i++] = c;
          c = fgetc(source_file);
      }
      if (c == EOF) {  // EOF inside string
          t.tp = ERR;
          t.ec = EofInStr;
          strcpy(t.lx, "Error: unexpected eof in string constant");
          t.ln = current_line;  // Ensure the correct line number
          return t;
      }
      token_str[i] = '\0';
      t.tp = STRING;
      strcpy(t.lx, token_str);
  }
   else if (!isprint(c) || strchr("{}()[].,;+-*/&|<>=~", c) == NULL) {  // Illegal symbol
      t.tp = ERR;
      t.ec = IllSym;
      snprintf(t.lx, 128, "Error: illegal symbol in source file");
  } else {  // Symbol
      token_str[0] = c;
      token_str[1] = '\0';
      t.tp = SYMBOL;
      strcpy(t.lx, token_str);
  }
  t.ln = current_line;
  return t;
}

// Get the next token from the source file
Token GetNextToken ()
{
  if (token_ready) {
    token_ready = 0;
    return current_token;
  }
  current_token = BuildToken();
  return current_token;
}

// peek (look) at the next token in the source file without removing it from the stream
Token PeekNextToken() {
  if (!token_ready) {
      current_token = BuildToken();
      token_ready = 1;
  }
  return current_token;
}

int StopLexer() {
  if (source_file) {
      fclose(source_file);
      source_file = NULL;
  }
  return 1;
}

// // do not remove the next line
// #ifndef TEST
// int main ()
// {
// 	// implement your main function here
//   // NOTE: the autograder will not use your main function

  
// 	return 0;
// }
// // do not remove the next line
// #endif
