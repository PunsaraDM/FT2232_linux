#define _POSIX_C_SOURCE 200809L
#include <sys/time.h>
#include "ftd2xx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int main(int argc,char **argv){
    if(argc!=3||strcmp(argv[1],"--disconnected")){fprintf(stderr,"Disconnect all DUT/GPIO wiring, then use --disconnected INDEX\n");return 2;}
    char *end;unsigned long i=strtoul(argv[2],&end,0);if(*end||i>2147483647)return 2;
    FT_HANDLE h=NULL;FT_STATUS s=FT_Open((int)i,&h);if(s)return 1;
    BYTE cmd=0xaa,rx[2]={0};DWORD n=0,total=0;
#define TRY(expr) do{s=(expr);if(s)goto cleanup;}while(0)
    TRY(FT_SetTimeouts(h,1000,1000));TRY(FT_SetBitMode(h,0,0));TRY(FT_SetBitMode(h,0,2));
    {struct timespec delay={0,20000000};nanosleep(&delay,NULL);}
    TRY(FT_Write(h,&cmd,1,&n));if(n!=1){s=FT_IO_ERROR;goto cleanup;}
    while(total<2){TRY(FT_Read(h,rx+total,2-total,&n));if(!n){s=FT_IO_ERROR;goto cleanup;}total+=n;}
    printf("Response: %02X %02X\n",rx[0],rx[1]);if(rx[0]!=0xfa||rx[1]!=0xaa)s=FT_IO_ERROR;
cleanup:
    {FT_STATUS reset=FT_SetBitMode(h,0,0),close=FT_Close(h);if(!s)s=reset?reset:close;}
    if(!s)puts("MPSSE TEST PASSED");
    return s?1:0;
}
