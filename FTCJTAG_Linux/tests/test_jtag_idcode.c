/* DUT parameters are provided by the operator. No SRAM writes or programming. */
#include "FTCJTAG.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static int number(const char *s,uint32_t *v){char *end;unsigned long n=strtoul(s,&end,0);if(!*s||*end||n>UINT32_MAX)return 0;*v=n;return 1;}
int main(int argc,char **argv){
    if(argc!=4&&argc!=7){fprintf(stderr,"Usage: %s INDEX DIVISOR EXPECTED_IDCODE [IR_BITS IDCODE_OPCODE DR_BITS]\nNo IR parameters: read reset-selected 32-bit DR. Requires reviewed DUT wiring and chain details.\n",argv[0]);return 2;}
    uint32_t index,divisor,expected,irbits=0,opcode=0,drbits=32;
    if(!number(argv[1],&index)||!number(argv[2],&divisor)||!number(argv[3],&expected)||divisor>65535)return 2;
    if(argc==7&&(!number(argv[4],&irbits)||!number(argv[5],&opcode)||!number(argv[6],&drbits)||irbits<2||irbits>32||drbits<2||drbits>32))return 2;
    if(irbits&&irbits<32&&(opcode>>irbits))return 2;
    char name[64],channel[8];DWORD loc,type,n=0;FTC_HANDLE handle=0;FTC_STATUS status;
    WriteDataByteBuffer tx={0};ReadDataByteBuffer rx={0};
#define STEP(expr) do{status=(expr);if(status){fprintf(stderr,"%s: %u\n",#expr,status);goto cleanup;}}while(0)
    STEP(JTAG_GetHiSpeedDeviceNameLocIDChannel(index,name,sizeof name,&loc,channel,sizeof channel,&type));
    STEP(JTAG_OpenHiSpeedDevice(name,loc,channel,&handle));STEP(JTAG_InitDevice(handle,divisor));
    if(irbits){for(unsigned i=0;i<4;++i)tx[i]=(BYTE)(opcode>>(8*i));STEP(JTAG_Write(handle,TRUE,irbits,&tx,(irbits+7)/8,RUN_TEST_IDLE_STATE));}
    STEP(JTAG_Read(handle,FALSE,drbits,&rx,&n,RUN_TEST_IDLE_STATE));
    {uint32_t id=0;for(DWORD i=0;i<n;++i)id|=(uint32_t)rx[i]<<(8*i);printf("DR: 0x%08x, expected 0x%08x\n",id,expected);if(id!=expected)status=FTC_IO_ERROR;}
cleanup:
    if(handle){FTC_STATUS close=JTAG_Close(handle);if(!status)status=close;}
    return status?1:0;
}
