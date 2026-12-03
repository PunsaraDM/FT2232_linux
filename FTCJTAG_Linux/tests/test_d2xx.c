#include <sys/time.h>
#include "ftd2xx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
    DWORD count=0;FT_STATUS s=FT_CreateDeviceInfoList(&count);if(s)return 1;
    printf("Interfaces found: %u\n",count);
    if(argc!=3||strcmp(argv[1],"--open")){puts("Enumeration only. Use --open INDEX to open/close one interface.");return 0;}
    char *end;unsigned long i=strtoul(argv[2],&end,0);if(*end||i>=count)return 2;
    FT_HANDLE h=NULL;s=FT_Open((int)i,&h);if(s)return 1;s=FT_Close(h);
    if(!s)puts("D2XX TEST PASSED");
    return s?1:0;
}
