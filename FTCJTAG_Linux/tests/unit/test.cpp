#include "FTCJTAG.h"
#include "ftd2xx.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>
extern "C" {
void mock_limits(int,int); void mock_failure(int,int); void mock_devices(int,int,int);
void mock_clear(int); int mock_tap(int); unsigned mock_scan_bits(int);
unsigned mock_bit(int,unsigned); unsigned mock_log(int,BYTE *,unsigned); int mock_closes();
void mock_echo(int);
void mock_variant(unsigned);
}
#define OK(expr) do { FTC_STATUS s=(expr); if(s){std::fprintf(stderr,"line %d status %u: %s\n",__LINE__,s,#expr);std::abort();} } while(0)
static_assert(sizeof(FTC_HANDLE)==4 && sizeof(FT_HANDLE)==8,"tokens preserve public ABI and native pointers");
static_assert(sizeof(FTC_STATUS)==4 && sizeof(FTH_INPUT_OUTPUT_PINS)==64,"C++ header ABI");
static WriteDataByteBuffer out;
static ReadDataByteBuffer in;
static ReadCmdSequenceDataByteBuffer sequence;
FTC_HANDLE open_device(unsigned i) {
    char name[64], channel[8]; DWORD loc,type;
    OK(JTAG_GetHiSpeedDeviceNameLocIDChannel(i,name,sizeof name,&loc,channel,sizeof channel,&type));
    assert(type==FT2232H_DEVICE_TYPE || type==FT4232H_DEVICE_TYPE);
    FTC_HANDLE h=0; OK(JTAG_OpenHiSpeedDevice(name,loc,channel,&h)); assert(h); return h;
}
void idle(FTC_HANDLE h) { OK(JTAG_Write(h,FALSE,2,&out,1,RUN_TEST_IDLE_STATE)); }
int main() {
    for(unsigned i=0;i<sizeof out;++i) out[i]=static_cast<BYTE>(i*37+0xa5);
    DWORD count=0,hz=0,type=0,n=0;
    assert(JTAG_GetNumHiSpeedDevices(nullptr)==FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER);
    OK(JTAG_GetNumHiSpeedDevices(&count)); assert(count==2);
    char name[64],channel[8]; DWORD loc=0;
    OK(JTAG_GetHiSpeedDeviceNameLocIDChannel(0,name,sizeof name,&loc,channel,sizeof channel,&type));
    assert(channel[0]=='A' && loc!=0);
    char small[14]; std::memset(small,0x55,sizeof small);
    assert(JTAG_GetHiSpeedDeviceNameLocIDChannel(0,small,strlen(name),&loc,channel,sizeof channel,&type)==FTC_DEVICE_NAME_BUFFER_TOO_SMALL);
    for(char c:small) assert(c==0x55);
    FTC_HANDLE invalid=0;
    assert(JTAG_OpenHiSpeedDevice(name,loc,const_cast<char *>("B"),&invalid)==FTC_INVALID_CHANNEL);
    assert(JTAG_OpenHiSpeedDevice(name,loc+1,const_cast<char *>("A"),&invalid)==FTC_INVALID_LOCATION_ID);
    FTC_HANDLE a=open_device(0),again=open_device(0),b=open_device(1); assert(a==again && a!=b);
    assert(JTAG_OpenHiSpeedDevice(name,loc,const_cast<char *>("B"),&invalid)==FTC_INVALID_CHANNEL);
    OK(JTAG_GetHiSpeedDeviceType(a,&type)); assert(type==FT2232H_DEVICE_TYPE);
    OK(JTAG_InitDevice(a,29)); OK(JTAG_InitDevice(b,59)); assert(mock_tap(0)==1 && mock_tap(1)==1);
    BYTE log[4096];unsigned size=mock_log(0,log,sizeof log);
    bool sync=false,mode=false;for(unsigned i=0;i<size;++i){sync|=log[i]==0xaa;mode|=log[i]==0x8a;}assert(sync&&mode);
    OK(JTAG_SetClock(a,29,&hz));assert(hz==1000000);
    OK(JTAG_TurnOnDivideByFiveClockingHiSpeedDevice(a));OK(JTAG_SetClock(a,29,&hz));assert(hz==200000);
    OK(JTAG_TurnOffDivideByFiveClockingHiSpeedDevice(a));
    OK(JTAG_GetHiSpeedDeviceClock(65535,&hz));assert(hz==457);
    assert(JTAG_SetClock(a,65536,&hz)==FTC_INVALID_CLOCK_DIVISOR);
    OK(JTAG_SetDeviceLatencyTimer(a,2));BYTE latency=0;OK(JTAG_GetDeviceLatencyTimer(a,&latency));assert(latency==2);
    assert(JTAG_SetDeviceLatencyTimer(a,1)==FTC_INVALID_TIMER_VALUE);
    assert(JTAG_Read(a,0,0,&in,&n,2)==FTC_INVALID_NUMBER_BITS);
    assert(JTAG_Write(a,0,8,&out,0,2)==FTC_INVALID_NUMBER_BYTES);
    assert(JTAG_Write(a,0,9,&out,1,2)==FTC_NUMBER_BYTES_TOO_SMALL);
    assert(JTAG_Write(a,0,8,&out,1,7)==FTC_INVALID_TAP_CONTROLLER_STATE);
    assert(JTAG_Write(a,0,8,nullptr,1,2)==FTC_NULL_WRITE_DATA_BUFFER_POINTER);
    assert(JTAG_Read(a,0,8,&in,nullptr,2)==FTC_NULL_INPUT_OUTPUT_BUFFER_POINTER);
    idle(a);mock_clear(0);OK(JTAG_Write(a,0,8,&out,1,2));
    const BYTE golden[]={0x4b,2,1,0x1b,6,0xa5,0x4b,2,0x83};
    size=mock_log(0,log,sizeof log);assert(size==sizeof golden&&!memcmp(log,golden,size));
    mock_clear(0);OK(JTAG_GenerateClockPulses(a,13));assert(mock_tap(0)==1);
    assert(JTAG_GenerateClockPulses(a,0)==FTC_INVALID_NUMBER_CLOCK_PULSES);
    mock_clear(0);OK(JTAG_GenerateClockPulsesHiSpeedDevice(a,FALSE,1,FALSE,FALSE));
    size=mock_log(0,log,sizeof log);assert(size==2&&log[0]==0x8e&&log[1]==0);
    assert(JTAG_GenerateClockPulsesHiSpeedDevice(a,FALSE,9,FALSE,FALSE)==FTC_INVALID_NUMBER_SINGLE_CLOCK_PULSES);
    const int states[6]={0,1,6,13,4,11};
    unsigned cases=0;
    for(unsigned ir=0;ir<2;++ir) for(unsigned end=1;end<=6;++end)
      for(unsigned bits : {2u,3u,7u,8u,9u,15u,16u,17u,31u,32u,33u,257u}) {
        idle(a); mock_clear(0);
        OK(JTAG_Write(a,ir,bits,&out,(bits+7)/8,end));
        assert(mock_tap(0)==states[end-1]); assert(mock_scan_bits(0)==bits);
        for(unsigned j=0;j<bits;++j) assert(mock_bit(0,j)==((out[j/8]>>(j%8))&1u));
        idle(a);mock_clear(0);std::memset(in,0xcc,sizeof in);n=0;
        OK(JTAG_Read(a,ir,bits,&in,&n,end));assert(n==(bits+7)/8);assert(mock_tap(0)==states[end-1]);
        for(unsigned j=0;j<bits;++j) assert(((in[j/8]>>(j%8))&1u)==((0x96u>>(j%8))&1u));
        assert(in[n]==0xcc); ++cases;
      }
    // Every abstract starting state, IR/DR choice and final state against an independent TAP graph.
    for(unsigned start=1;start<=6;++start) for(unsigned ir=0;ir<2;++ir) for(unsigned end=1;end<=6;++end){
        OK(JTAG_Write(a,0,8,&out,1,start));OK(JTAG_Write(a,ir,8,&out,1,end));assert(mock_tap(0)==states[end-1]);++cases;
    }
    OK(JTAG_SetLoopback(a,TRUE));mock_limits(7,3);
    for(unsigned bits:{8u,9u,32u,32776u,524280u}){
        idle(a);n=0;OK(JTAG_WriteRead(a,0,bits,&out,(bits+7)/8,&in,&n,2));assert(n==(bits+7)/8);
        for(unsigned j=0;j<bits;++j)assert(((in[j/8]>>(j%8))&1u)==((out[j/8]>>(j%8))&1u));++cases;
    }
    mock_limits(4096,32768); OK(JTAG_SetLoopback(a,FALSE));
    FTC_INPUT_OUTPUT_PINS low={TRUE,TRUE,TRUE,FALSE,TRUE,TRUE,TRUE,FALSE};
    FTH_INPUT_OUTPUT_PINS high={TRUE,TRUE,TRUE,FALSE,TRUE,TRUE,TRUE,FALSE,TRUE,TRUE,TRUE,FALSE,TRUE,TRUE,TRUE,FALSE};
    FTC_LOW_HIGH_PINS lr={};FTH_LOW_HIGH_PINS hr={};
    OK(JTAG_SetHiSpeedDeviceGPIOs(a,TRUE,&low,TRUE,&high));OK(JTAG_GetHiSpeedDeviceGPIOs(a,TRUE,&lr,TRUE,&hr));
    assert(lr.bPin1LowHighState && !lr.bPin2LowHighState && hr.bPin7LowHighState && !hr.bPin8LowHighState);
    // Independent device contexts: leave A in PauseDR, operate B, then resume A.
    OK(JTAG_Write(a,0,8,&out,1,3));OK(JTAG_Write(b,1,8,&out,1,4));OK(JTAG_Write(a,0,8,&out,1,2));assert(mock_tap(0)==1&&mock_tap(1)==13);
    idle(a);mock_clear(0);OK(JTAG_ClearDeviceCmdSequence(a));
    for(int i=0;i<125;++i){OK(JTAG_AddDeviceWriteReadCmd(a,0,9,&out,2,2));}
    OK(JTAG_SetLoopback(a,TRUE));n=0;OK(JTAG_ExecuteCmdSequence(a,&sequence,&n));assert(n==250);
    for(unsigned i=0;i<n;i+=2){assert(sequence[i]==out[0]);assert((sequence[i+1]&1)==(out[1]&1));}
    assert(JTAG_ExecuteCmdSequence(a,&sequence,&n)==FTC_NO_COMMAND_SEQUENCE);
    OK(JTAG_ClearDeviceCmdSequence(a));OK(JTAG_AddDeviceReadCmd(a,0,524280,2));OK(JTAG_AddDeviceReadCmd(a,0,524272,2));
    assert(JTAG_AddDeviceReadCmd(a,0,524280,2)==FTC_COMMAND_SEQUENCE_BUFFER_FULL);OK(JTAG_ClearDeviceCmdSequence(a));
    mock_failure(FTC_IO_ERROR,0);assert(JTAG_SetDeviceLatencyTimer(a,4)==FTC_IO_ERROR);assert(JTAG_SetLoopback(a,1)==FTC_IO_ERROR);
    assert(JTAG_Write(a,0,8,&out,1,2)==FTC_IO_ERROR);mock_failure(0,0);OK(JTAG_InitDevice(a,29));
    mock_failure(0,FTC_IO_ERROR);assert(JTAG_Read(a,0,8,&in,&n,2)==FTC_IO_ERROR);mock_failure(0,0);OK(JTAG_InitDevice(a,29));
    std::thread t1([&]{for(int i=0;i<100;++i)OK(JTAG_SetClock(a,29,&hz));});
    std::thread t2([&]{DWORD local;for(int i=0;i<100;++i)OK(JTAG_SetClock(b,59,&local));});t1.join();t2.join();
    mock_limits(0,32768);assert(JTAG_Write(a,0,8,&out,1,2)==FTC_FAILED_TO_COMPLETE_COMMAND);mock_limits(4096,32768);
    OK(JTAG_InitDevice(a,29));mock_echo(0);assert(JTAG_InitDevice(a,29)==FTC_FAILED_TO_COMPLETE_COMMAND);mock_echo(1);
    OK(JTAG_Close(a));OK(JTAG_Close(b));assert(JTAG_Close(a)==FTC_INVALID_HANDLE);assert(mock_closes()==2);
    mock_devices(4,1,0);OK(JTAG_GetHiSpeedDeviceNameLocIDChannel(0,name,sizeof name,&loc,channel,sizeof channel,&type));
    assert(JTAG_OpenHiSpeedDevice(name,loc,channel,&invalid)==FTC_DEVICE_IN_USE);
    mock_devices(4,0,1);OK(JTAG_GetHiSpeedDeviceNameLocIDChannel(0,name,sizeof name,&loc,channel,sizeof channel,&type));
    assert(JTAG_OpenHiSpeedDevice(name,loc,channel,&invalid)==FTC_DEVICE_IN_USE);
    mock_devices(64,0,0);assert(JTAG_GetNumHiSpeedDevices(&count)==FTC_INSUFFICIENT_RESOURCES);
    mock_devices(0,0,0);OK(JTAG_GetNumHiSpeedDevices(&count));assert(!count);
    mock_variant(FT_DEVICE_2232C);mock_devices(2,0,0);OK(JTAG_GetNumDevices(&count));assert(count==1);
    FTC_HANDLE legacy=0;OK(JTAG_Open(&legacy));OK(JTAG_InitDevice(legacy,29));
    OK(JTAG_SetGPIOs(legacy,TRUE,&low,TRUE,&low));FTC_LOW_HIGH_PINS legacy_high={};
    OK(JTAG_GetGPIOs(legacy,TRUE,&lr,TRUE,&legacy_high));assert(legacy_high.bPin1LowHighState);
    OK(JTAG_ClearCmdSequence());OK(JTAG_AddWriteCmd(0,8,&out,1,2));OK(JTAG_AddReadCmd(0,8,2));
    OK(JTAG_ExecuteCmdSequence(legacy,&sequence,&n));assert(n==1);OK(JTAG_Close(legacy));
    mock_variant(FT_DEVICE_4232H);mock_devices(2,0,0);FTC_HANDLE quad=open_device(0);
    OK(JTAG_GetHiSpeedDeviceType(quad,&type));assert(type==FT4232H_DEVICE_TYPE);OK(JTAG_InitDevice(quad,29));OK(JTAG_Close(quad));
    std::printf("PASS: %u scan/state cases; ABI, clocks, GPIO, short I/O, queue growth/bounds, selection, thread serialization, faults, timeouts, cleanup\n",cases);
}
