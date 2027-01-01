#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib,"bcrypt.lib")

#pragma comment(linker,"/EXPORT:InitializeASI=_InitializeASI")
#ifndef _M_IX86
#error Build for Win32
#endif
static wchar_t path[MAX_PATH];
static int verifyFile(const wchar_t *file,const BYTE *hash,DWORD length){
 BYTE digest[32]; int ok=0;
 HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,0,NULL);
 if(f==INVALID_HANDLE_VALUE)return 0;
 LARGE_INTEGER size;
 if(GetFileSizeEx(f,&size)&&size.QuadPart==length){
  HANDLE m=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);
  if(m){
   BYTE *p=MapViewOfFile(m,FILE_MAP_READ,0,0,0);
   if(p){
    ok=BCryptHash(BCRYPT_SHA256_ALG_HANDLE,NULL,0,p,length,digest,32)==0&&!memcmp(digest,hash,32);
    UnmapViewOfFile(p);
   }
   CloseHandle(m);
  }
 }
 CloseHandle(f);
 return ok;
}


#include <math.h>
static int supported(void){
 static const BYTE hash[32]={0xa8,0xdc,0xfe,0x45,0xda,0x2a,0x91,0x45,0x52,0x88,0x45,0xa8,0x63,0x10,0x16,0x11,0x07,0x48,0x96,0xf2,0x45,0x3a,0x4c,0xc1,0x6a,0x36,0x03,0x97,0xf7,0xec,0xda,0x28};
 static const BYTE rescue[32]={0xea,0x36,0x06,0x89,0x4c,0xba,0x9c,0x55,0xb2,0xd2,0x01,0xdd,0x9a,0x4b,0x78,0x2c,0xe9,0x1e,0x22,0x42,0x06,0x39,0xb5,0x64,0x45,0x42,0xeb,0x89,0x95,0x50,0xdc,0xdc};
 wchar_t file[MAX_PATH];
 if(!verifyFile(path,hash,2342912)||wcscpy_s(file,MAX_PATH,path))return 0;
 wchar_t *leaf=wcsrchr(file,L'\\');
 if(!leaf||MAX_PATH-(leaf+1-file)<32)return 0;
 wcscpy_s(leaf+1,MAX_PATH-(leaf+1-file),L"Levels\\rescue.stream");
 return verifyFile(file,rescue,18471388);
}

#ifdef TEST
static volatile DWORD fake[0x30000];
#define READ(a) fake[((a)-0x600000)/4]
#define SCRIPT_OPERAND dword ptr [fake+1f65ch]
#else
#define READ(a) (*(volatile DWORD *)(a))
#define SCRIPT_OPERAND dword ptr ds:[0061f65ch]
#endif
#define LEVEL READ(0x606a38)
#define SLOT READ(0x61fc00)
#define STATE READ(0x61fc08)
#define ID READ(0x61fc0c)
#define START READ(0x61fc10)
#define TICK READ(0x618368)
#define SCRIPT READ(0x61f65c)
#define RECORD (READ(0x61f658)-1)


#define OWNER_MEM SCRIPT_OPERAND
static DWORD cameraScript,activeScript,sceneId,startTime,baseOp;
static DWORD attempts,firstTick,zeroCount,zeroStart;
static int gatePassed,finished;
static float best;
static const float recoveryLimit=6.25f;

static int sameScene(DWORD owner){
 return owner && SCRIPT==owner && LEVEL==10 && !SLOT && ID==sceneId && START==startTime;
}

// The original mode-1 state store has already populated the scene ID and clock.
static void __cdecl observe(DWORD op){
 if(SLOT)return;
 cameraScript=activeScript=0;
 if(LEVEL!=10||STATE!=1||!ID||!SCRIPT||(RECORD!=13&&RECORD!=79))return;
 DWORD w[10];
 if(!ReadProcessMemory(GetCurrentProcess(),(void*)op,w,sizeof w,NULL)||
    w[0]!=0x5cecd4||(w[2]&255)!=1)return;
 sceneId=ID;startTime=START;baseOp=op;
 attempts=firstTick=zeroCount=zeroStart=0;
 gatePassed=finished=0;best=1e20f;
 if(RECORD==13){
  DWORD table,rows[3],camera,behavior;
  HANDLE self=GetCurrentProcess();
  if(ReadProcessMemory(self,(void*)(SCRIPT+16),&table,4,NULL)&&table&&
     ReadProcessMemory(self,(void*)(table+13*4),rows,sizeof rows,NULL)&&rows[0]==op&&
     ReadProcessMemory(self,(void*)rows[1],&camera,4,NULL)&&camera==0x5d0a40&&
     ReadProcessMemory(self,(void*)rows[2],&behavior,4,NULL)&&behavior==0x5ce370)cameraScript=SCRIPT;
 }
 if(RECORD==79&&w[3]==0x5ce450&&w[6]==0x5d0a40)activeScript=SCRIPT;
}

// Only the first slide's camera comparison can return a different result.
static DWORD __cdecl compared(DWORD result,float lhs,float rhs){
 if(!sameScene(cameraScript)||finished)return result;
 if(RECORD==47&&(result&255))gatePassed=1;
 if(RECORD!=55)return result;
 // Any observed progress permanently excludes this scene from recovery.
 if(lhs!=0.0f||rhs!=90.0f||(result&255)){finished=1;return result;}
 if(STATE!=0xffffffff||!gatePassed){zeroCount=0;return result;}
 if(!zeroCount)zeroStart=TICK;
 zeroCount++;
 if(zeroCount<150||TICK-START<6000||TICK-zeroStart<5000)return result;
 finished=1;
 return (result&0xffffff00u)|1;
}

// Second slide: change just this comparison, never the actor position.
static int __cdecl metric(DWORD op,float val,float limit){
 if(!sameScene(activeScript)||finished)return 0;

 if(STATE!=0xffffffff||RECORD!=204||op-baseOp!=0x9cc||limit!=5.0f||
    !(val>=0&&val<100000))return 0;
 if(!attempts)firstTick=TICK;
 attempts++;
 if(val<best)best=val;
 if(val<=5.0f){finished=1;return 0;}
 if(attempts>=60&&TICK-firstTick>=1900&&best<=5.25f&&val<=recoveryLimit){
  finished=1;return 1;
 }
 return 0;
}
static DWORD moveNext=0x437543,checkNext=0x4305d6;
static const BYTE sceneSig[]={0x0f,0xb6,0x4e,0x08,0x3b,0xf9,0x0f,0x95,0xc3};
static DWORD sceneNext=0x43842a;
__declspec(naked) static void sceneHook(void){
 __asm {

  pushfd
  pushad
  mov ebx,esp
  sub esp,528
  and esp,-16
  fxsave [esp]
  fninit
  push esi
  call observe
  add esp,4
  fxrstor [esp]
  mov esp,ebx
  popad
  popfd
  movzx ecx,byte ptr [esi+8]
  cmp edi,ecx
  jmp dword ptr [sceneNext]
 }
}
__declspec(naked) static void moveHook(void){
 __asm {
  pushfd
  push eax
  mov eax,activeScript
  test eax,eax
  jz done
  cmp eax,SCRIPT_OPERAND
  jne done
  pop eax
  pushad
  mov edi,esp
  sub esp,528
  and esp,-16
  fxsave [esp]
  fninit
  fld tbyte ptr [esp+32]
  push dword ptr [edi+76]
  push eax
  fstp dword ptr [esp]
  push ebx
  call metric
  add esp,12
  fxrstor [esp]
  mov esp,edi
  test eax,eax
  jz unchanged
  popad
  popfd
  fcomp dword ptr [recoveryLimit]
  fnstsw ax
  jmp dword ptr [moveNext]
 unchanged:
  popad
  jmp finish
 done:
  pop eax
 finish:
  popfd
  fcomp dword ptr [esp+28h]
  fnstsw ax
  jmp dword ptr [moveNext]
 }
}
__declspec(naked) static void checkHook(void){
 __asm {
  push edx
  mov edx,cameraScript
  test edx,edx
  jz done
  cmp edx,OWNER_MEM
  jne done
  pop edx
  pushad
  mov edi,esp
  sub esp,528
  and esp,-16
  fxsave [esp]
  fninit
  push dword ptr [edi+40]
  push dword ptr [edi+32]
  push eax
  call compared
  mov [edi+28],eax
  add esp,12
  fxrstor [esp]
  mov esp,edi
  popad
  jmp finish
 done:
  pop edx
 finish:
  add esp,0ch
  test al,al
  jmp dword ptr [checkNext]
 }
}

typedef struct { DWORD va; void (__cdecl *hook)(void); const BYTE *sig; size_t len; DWORD old; } Site;
#define SITE(a,b) {a,b##Hook,b##Sig,sizeof b##Sig,0}
static const BYTE moveSig[]={0xd8,0x5c,0x24,0x28,0xdf,0xe0,0xf6,0xc4,0x41};
static const BYTE checkSig[]={0x83,0xc4,0x0c,0x84,0xc0,0x75,0x28};
static Site sites[]={SITE(0x438424,scene),SITE(0x43753d,move),SITE(0x4305d1,check)};
void __cdecl InitializeASI(void){
 static LONG once;
 if(InterlockedExchange(&once,1))return;
 DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
 if(!n||n>=MAX_PATH||GetModuleHandleW(NULL)!=(HMODULE)0x400000||
    !supported()||LEVEL!=0xffffffff||!IsProcessorFeaturePresent(PF_XMMI_INSTRUCTIONS_AVAILABLE))return;
 int ok;
 for(unsigned i=0;i<(sizeof sites/sizeof sites[0]);i++){
  Site *s=sites+i;
  if(memcmp((void*)s->va,s->sig,s->len)){return;}
 }
 HMODULE pin;
 if(!GetModuleHandleExW(5,(LPCWSTR)InitializeASI,&pin))return;
 unsigned count=0;
 for(;count<(sizeof sites/sizeof sites[0]);count++){
  Site *s=sites+count;
  if(!VirtualProtect((void*)s->va,5,PAGE_EXECUTE_READWRITE,&s->old))break;
 }
 ok=count==(sizeof sites/sizeof sites[0]);
 if(ok){
  for(unsigned i=0;i<count;i++){
   Site *s=sites+i;
   BYTE *p=(BYTE*)s->va;
   DWORD rel=(DWORD)s->hook-s->va-5;
   memcpy(p+1,&rel,4);p[0]=0xe9;
   if(!FlushInstructionCache(GetCurrentProcess(),p,5)){
    ok=0;
    for(unsigned j=0;j<=i;j++){
     memcpy((void*)sites[j].va,sites[j].sig,5);
     FlushInstructionCache(GetCurrentProcess(),(void*)sites[j].va,5);
    }
    break;
   }
  }
 }
 while(count){
  Site *s=sites+--count;DWORD tmp;
  if(!VirtualProtect((void*)s->va,5,s->old,&tmp))ok=0;
 }
}
#ifdef TEST
#include "test.h"
#endif

