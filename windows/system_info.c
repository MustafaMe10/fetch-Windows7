#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "system_info.h"

static int env_exists(const char *name) {
 DWORD needed = GetEnvironmentVariableA(name, NULL, 0);
 return needed != 0;
}
static void put(fetch_win_info_item *a,int cap,int *n,const char *k,const char *v) {
 if(!v||!v[0]||*n>=cap)return;
 snprintf(a[*n].label,sizeof(a[*n].label),"%s",k);
 snprintf(a[*n].value,sizeof(a[*n].value),"%s",v); ++*n;
}
static int regstr(HKEY root,const char *key,const char *name,char *out,DWORD size) {
 HKEY h; DWORD type=0,bytes=size; LONG rc;
 out[0]=0;
 if(RegOpenKeyExA(root,key,0,KEY_QUERY_VALUE,&h)!=ERROR_SUCCESS)return 0;
 rc=RegQueryValueExA(h,name,NULL,&type,(LPBYTE)out,&bytes); RegCloseKey(h);
 if(rc!=ERROR_SUCCESS||(type!=REG_SZ&&type!=REG_EXPAND_SZ)){out[0]=0;return 0;}
 out[size-1]=0; return out[0]!=0;
}
static void regput(fetch_win_info_item*a,int cap,int*n,const char*k,const char*key,const char*name) {
 char v[256]; if(regstr(HKEY_LOCAL_MACHINE,key,name,v,sizeof(v)))put(a,cap,n,k,v);
}
int fetch_win_collect_system_info(fetch_win_info_item *a,int cap) {
 int n=0; char v[256],host[128],user[128]; DWORD z; SYSTEM_INFO si;
 MEMORYSTATUSEX m; DISPLAY_DEVICEA dd; DEVMODEA dm; DWORD i,mask;
 const char *oskey="SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";
 if(!a||cap<=0)return 0;
 if(regstr(HKEY_LOCAL_MACHINE,oskey,"ProductName",v,sizeof(v))) {
  char ver[64]="",build[32]="",out[256];
  regstr(HKEY_LOCAL_MACHINE,oskey,"ReleaseId",ver,sizeof(ver));
  regstr(HKEY_LOCAL_MACHINE,oskey,"CurrentBuildNumber",build,sizeof(build));
  snprintf(out,sizeof(out),"%s%s%s%s%s",v,ver[0]?" ":"",ver,build[0]?" (Build ":"",build);
  if(build[0]){size_t q=strlen(out);if(q+1<sizeof(out)){out[q++]=')';out[q]=0;}}
  put(a,cap,&n,"OS",out);
 }
 regput(a,cap,&n,"CPU","HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0","ProcessorNameString");
 GetNativeSystemInfo(&si);
 snprintf(v,sizeof(v),"%lu logical processors",(unsigned long)si.dwNumberOfProcessors); put(a,cap,&n,"CPU cores",v);
 ZeroMemory(&m,sizeof(m));m.dwLength=sizeof(m);
 if(GlobalMemoryStatusEx(&m)){snprintf(v,sizeof(v),"%.2f / %.2f GiB (%.0f%% used)",(double)(m.ullTotalPhys-m.ullAvailPhys)/1073741824.0,(double)m.ullTotalPhys/1073741824.0,(double)m.dwMemoryLoad);put(a,cap,&n,"Memory",v);}
 for(i=0;i<8&&n<cap;i++){ZeroMemory(&dd,sizeof(dd));dd.cb=sizeof(dd);if(!EnumDisplayDevicesA(NULL,i,&dd,0))break;if(dd.StateFlags&DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)put(a,cap,&n,i?"GPU (also)":"GPU",dd.DeviceString);}
 ZeroMemory(&dm,sizeof(dm));dm.dmSize=sizeof(dm);
 if(EnumDisplaySettingsA(NULL,ENUM_CURRENT_SETTINGS,&dm)){snprintf(v,sizeof(v),"%lu x %lu @ %lu Hz",(unsigned long)dm.dmPelsWidth,(unsigned long)dm.dmPelsHeight,(unsigned long)dm.dmDisplayFrequency);put(a,cap,&n,"Display",v);}
 regput(a,cap,&n,"Motherboard","HARDWARE\\DESCRIPTION\\System\\BIOS","BaseBoardProduct");
 regput(a,cap,&n,"Board vendor","HARDWARE\\DESCRIPTION\\System\\BIOS","BaseBoardManufacturer");
 regput(a,cap,&n,"BIOS","HARDWARE\\DESCRIPTION\\System\\BIOS","BIOSVersion");
 regput(a,cap,&n,"BIOS date","HARDWARE\\DESCRIPTION\\System\\BIOS","BIOSReleaseDate");
 mask=GetLogicalDrives();
 for(i=0;i<26&&n<cap;i++)if(mask&(1u<<i)){char root[4]={(char)('A'+i),':','\\',0};ULARGE_INTEGER freeb,totalb;if(GetDriveTypeA(root)==DRIVE_FIXED&&GetDiskFreeSpaceExA(root,&freeb,&totalb,NULL)){char label[32];snprintf(label,sizeof(label),"Disk %c:",'A'+i);snprintf(v,sizeof(v),"%.1f / %.1f GiB free",(double)freeb.QuadPart/1073741824.0,(double)totalb.QuadPart/1073741824.0);put(a,cap,&n,label,v);}}
 z=sizeof(host);if(GetComputerNameA(host,&z))put(a,cap,&n,"Host",host);
 z=sizeof(user);if(GetUserNameA(user,&z))put(a,cap,&n,"User",user);
 { char shell[256]; DWORD shell_len=GetEnvironmentVariableA("COMSPEC",shell,sizeof(shell)); if(!shell_len||shell_len>=sizeof(shell)) snprintf(shell,sizeof(shell),"cmd.exe"); put(a,cap,&n,"Shell",shell); }
 put(a,cap,&n,"Terminal",env_exists("ConEmuPID")?"ConEmu":(env_exists("WT_SESSION")?"Windows Terminal":"Windows Console"));
 if(si.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_AMD64)put(a,cap,&n,"Architecture","x86_64");
 else if(si.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_INTEL)put(a,cap,&n,"Architecture","x86");
 {
  /* GetTickCount64 is monotonic and available on Windows Vista and later.
     Read it once so the displayed components always describe one instant. */
  ULONGLONG uptime_seconds = GetTickCount64() / 1000ULL;
  ULONGLONG days = uptime_seconds / 86400ULL;
  unsigned int hours = (unsigned int)((uptime_seconds / 3600ULL) % 24ULL);
  unsigned int minutes = (unsigned int)((uptime_seconds / 60ULL) % 60ULL);
  unsigned int seconds = (unsigned int)(uptime_seconds % 60ULL);
  if (days) {
   snprintf(v,sizeof(v),"%llu day%s, %02u:%02u:%02u",
            (unsigned long long)days, days == 1 ? "" : "s",
            hours, minutes, seconds);
  } else {
   snprintf(v,sizeof(v),"%02u:%02u:%02u",hours,minutes,seconds);
  }
  put(a,cap,&n,"Uptime",v);
 }
 return n;
}
#endif
