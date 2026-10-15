/**
 * @file dynstring.c
 * @author Tomáš Teplan (xteplat00)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void dyn_string(char** string, char c){

size_t length = strlen(*string);
char* temp = realloc(*string,length +2);
if (temp == NULL){
    free(*string);
    exit (1);
}

*string = temp;
(*string)[length] = c;
(*string)[length +1] = '\0';

}
int main (){

    return 0;
}
