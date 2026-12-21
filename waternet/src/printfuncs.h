#ifndef PRINTFUNCS_H
#define PRINTFUNCS_H

#include <stdbool.h>

void printNumber(int ax, int ay, int aNumber, int maxDigits, bool bigFont);
void printMessage(int ax, int ay, const char* amsg, bool bigFont);
void printCongratsScreen(int ax, int ay, const char* amsg, bool bigFont);


#endif