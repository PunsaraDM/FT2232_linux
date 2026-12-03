#include "FTCJTAG.h"
#include <dlfcn.h>
#include <stdio.h>
int main(int argc,char **argv){
    if(argc!=3)return 2;
    void *mock=dlopen(argv[1],RTLD_NOW|RTLD_GLOBAL),*lib=dlopen(argv[2],RTLD_NOW|RTLD_LOCAL);
    if(!mock||!lib){fprintf(stderr,"dlopen: %s\n",dlerror());return 1;}
    int (*closes)(void)=(int (*)(void))dlsym(mock,"mock_closes");
    FTC_STATUS (*name)(DWORD,LPSTR,DWORD,LPDWORD,LPSTR,DWORD,LPDWORD)=
        (FTC_STATUS (*)(DWORD,LPSTR,DWORD,LPDWORD,LPSTR,DWORD,LPDWORD))dlsym(lib,"JTAG_GetHiSpeedDeviceNameLocIDChannel");
    FTC_STATUS (*open_device)(LPSTR,DWORD,LPSTR,FTC_HANDLE *)=
        (FTC_STATUS (*)(LPSTR,DWORD,LPSTR,FTC_HANDLE *))dlsym(lib,"JTAG_OpenHiSpeedDevice");
    if(!closes||!name||!open_device)return 1;
    char description[64],channel[8];DWORD loc,type;FTC_HANDLE handle=0;int before=closes();
    if(name(0,description,sizeof description,&loc,channel,sizeof channel,&type)||open_device(description,loc,channel,&handle))return 1;
    if(dlclose(lib)||closes()!=before+1)return 1;
    if(dlclose(mock))return 1;
    puts("PASS: dlopen/dlclose cleans an unclosed native handle and queue resources");return 0;
}
