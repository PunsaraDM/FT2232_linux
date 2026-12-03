/* Explicit pin-driving opt-in: disconnect DUT and every external GPIO connection. */
#include "FTCJTAG.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv) {
    int exercise=argc==3&&!strcmp(argv[1],"--disconnected");
    if(argc>1&&!exercise&&strcmp(argv[1],"--list")){fprintf(stderr,"Usage: %s --list | --disconnected INDEX\n",argv[0]);return 2;}
    DWORD count=0;FTC_STATUS status=JTAG_GetNumHiSpeedDevices(&count);
    if(status){fprintf(stderr,"enumerate: %u\n",status);return 1;}
    printf("MPSSE interfaces: %u\n",count);
    for(DWORD i=0;i<count;++i){char name[64],ch[8];DWORD loc,type;
        status=JTAG_GetHiSpeedDeviceNameLocIDChannel(i,name,sizeof name,&loc,ch,sizeof ch,&type);
        if(status)return 1;
        printf("%u: %s channel %s location 0x%08x type %u\n",i,name,ch,loc,type);
    }
    if(!exercise)return 0;
    char *end;unsigned long index=strtoul(argv[2],&end,0);if(*end||index>=count)return 2;
    char name[64],ch[8];DWORD loc,type,hz,n=0;FTC_HANDLE handle=0;BYTE timer=0;
    WriteDataByteBuffer tx={0xa5,0x5a,0x3c,0xc3};ReadDataByteBuffer rx={0};
#define STEP(expr) do{status=(expr);if(status){fprintf(stderr,"%s: status %u\n",#expr,status);goto cleanup;}}while(0)
    STEP(JTAG_GetHiSpeedDeviceNameLocIDChannel(index,name,sizeof name,&loc,ch,sizeof ch,&type));
    if(type!=FT2232H_DEVICE_TYPE){fprintf(stderr,"This test requires an FT2232H\n");return 2;}
    STEP(JTAG_OpenHiSpeedDevice(name,loc,ch,&handle));STEP(JTAG_GetHiSpeedDeviceType(handle,&type));
    STEP(JTAG_InitDevice(handle,29));STEP(JTAG_SetClock(handle,29,&hz));
    STEP(JTAG_SetDeviceLatencyTimer(handle,2));STEP(JTAG_GetDeviceLatencyTimer(handle,&timer));
    if(timer!=2||hz!=1000000){status=FTC_IO_ERROR;goto cleanup;}
    STEP(JTAG_SetLoopback(handle,TRUE));
    STEP(JTAG_WriteRead(handle,FALSE,32,&tx,4,&rx,&n,RUN_TEST_IDLE_STATE));
    if(n!=4||memcmp(tx,rx,4)){fprintf(stderr,"Internal loopback mismatch\n");status=FTC_IO_ERROR;goto cleanup;}
    puts("PASS: FT2232H open/type/init/clock/latency/internal loopback");
cleanup:
    if(handle){FTC_STATUS off=JTAG_SetLoopback(handle,FALSE),close=JTAG_Close(handle);if(!status)status=off?off:close;}
    return status?1:0;
}
