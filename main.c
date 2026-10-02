#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "mymalloc.h"

int main() {
    int*ptr = (int*)myalloc(100);
    print_list();
    char* ptr2 = (char*)myalloc(50);
    print_list();
    myfree(ptr);
    print_list();
    myfree(ptr2);
    print_list();


    return 0;
}