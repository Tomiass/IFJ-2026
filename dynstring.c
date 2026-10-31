//author: Tomáš Teplan (xteplat00)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>


//reads word from stdin. Later use for keyword detection
void dyn_string(char** string,FILE* stream){

    size_t length = 0;
    int c;
    
    while((c = fgetc(stream)) != EOF && !isspace(c)){
        char* temp = realloc(*string,length +2);
        if (temp == NULL){
        free(*string);
        exit (1);
        }
        *string = temp;
        (*string)[length] = (char)c;
        length++;
        

    }
    if(*string != NULL) (*string)[length] = '\0';

}    
