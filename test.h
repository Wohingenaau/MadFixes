#include <assert.h>
__declspec(naked) static void testReturn(void){__asm ret}
__declspec(noinline) static DWORD sampleMove(float value){
 DWORD status;
 moveNext=(DWORD)testReturn;
 __asm {
  mov ebx,001009cch
  fld value
  sub esp,40
  mov dword ptr [esp+36],40a00000h
  call moveHook
  add esp,40
  movzx eax,ax
  mov status,eax
 }
 return status&0x4100;
}
__declspec(naked) static DWORD tryCamera(void){
 __asm {
  push offset back
  push 42b40000h
  push 2
  push 0
  mov eax,12340000h
  jmp checkHook
 back:
  ret
 }
}
int wmain(int argc,wchar_t **argv){
 assert(argc==2);
 int synthetic=wcscmp(argv[1],L"--selftest")==0;
 if(!synthetic){
 assert(!wcscpy_s(path,MAX_PATH,argv[1]));
 assert(supported());
 FILE *fp=NULL;BYTE bytes[32];
 assert(!_wfopen_s(&fp,path,L"rb"));
 for(unsigned i=0;i<(sizeof sites/sizeof sites[0]);i++){
  Site *s=sites+i;
  assert(!fseek(fp,s->va-0x400000,SEEK_SET));
  assert(fread(bytes,1,s->len,fp)==s->len&&!memcmp(bytes,s->sig,s->len));
 }
 fclose(fp);
 }

 DWORD first[10]={0x5cecd4,0,1},second[10]={0x5cecd4,0,1,0x5ce450,0,0,0x5d0a40};
 DWORD owner[5]={0},table[16]={0},cam=0x5d0a40,beh=0x5ce370;
 owner[4]=(DWORD)table;table[13]=(DWORD)first;table[14]=(DWORD)&cam;table[15]=(DWORD)&beh;
 SCRIPT=(DWORD)owner;checkNext=(DWORD)testReturn;
 LEVEL=10;SLOT=0;START=0;
 for(unsigned mode=0;mode<10;mode++){
  ID=mode+1;STATE=1;TICK=0;READ(0x61f658)=14;
  beh=mode==9?0:0x5ce370;
  observe((DWORD)first);
  assert(!activeScript&&!!cameraScript==(mode!=9));
  TICK=976;if(mode!=1)STATE=0xffffffff;
  READ(0x61f658)=48;TICK=1009;compared(mode==2?0:1,1,1.009f);
  READ(0x61f658)=mode==3?57:56;
  if(mode==4)SLOT=1;
  if(mode==5)LEVEL=9;
  if(mode==6)ID++;
  if(mode==7)SCRIPT=123;
  unsigned n=0;
  for(unsigned i=0;i<250;i++){
   TICK+=33;
   if(mode==8&&i==1)assert(compared(0,1,90)==0);
   DWORD v=tryCamera();assert(v==0x12340000||v==0x12340001);
   if(v&1){assert(i==152&&TICK==6058);n++;}
  }
  assert(n==(mode==0?1u:0u));
  SLOT=0;LEVEL=10;SCRIPT=(DWORD)owner;
 }
 for(unsigned i=0;i<5;i++){
  ID++;STATE=1;READ(0x61f658)=80;observe((DWORD)second);
  assert(!cameraScript&&activeScript==SCRIPT);
  baseOp=0x100000;TICK=8217;READ(0x61f658)=205;
  assert(!sampleMove(5.1f)&&!attempts);
  STATE=0xffffffff;SCRIPT=124;assert(!sampleMove(5.1f)&&!attempts);SCRIPT=(DWORD)owner;
  assert(!metric(0x1009cd,5.1f,5)&&!metric(0x1009cc,5.1f,6)&&!attempts);
  if(i==1){
   for(int j=0;j<33;j++){assert(!sampleMove(5.764636f));TICK+=33;}
   assert(sampleMove(4.764838f)==0x100&&attempts==34&&finished);continue;
  }
  for(int j=0;j<59;j++){assert(!sampleMove(i==2?5.4f:5.096075f));if(i!=3)TICK+=33;}
  if(i==4)ID++;
  assert(sampleMove(6.097392f)==(i==0?0x100u:0u));
  assert(!sampleMove(6.097392f));
 }
 beh=0x5ce370;
 for(int j=-1;j<256;j++){
  if(j==10)continue;
  for(int slide=0;slide<2;slide++){
   DWORD op=slide?(DWORD)second:(DWORD)first;
   LEVEL=10;STATE=1;ID++;READ(0x61f658)=slide?80:14;
   observe(op);
   assert((slide?activeScript:cameraScript)==SCRIPT);
   LEVEL=(DWORD)j;STATE=0xffffffff;
   READ(0x61f658)=48;compared(1,1,1);
   assert(!gatePassed);
   gatePassed=1;zeroCount=149;attempts=59;best=5.1f;TICK=10000;
   baseOp=0x100000;READ(0x61f658)=slide?205:56;
   if(slide)assert(!sampleMove(5.1f));
   else assert(tryCamera()==0x12340000);
   assert(!finished&&attempts==59&&zeroCount==149);
   STATE=1;READ(0x61f658)=slide?80:14;observe(op);
   assert(!cameraScript&&!activeScript);
  }
 }
 if(!synthetic)puts("PASS original files and three hook signatures");
 else puts("SKIP original files and three hook signatures (synthetic mode)");
 puts("PASS both skip fixes, normal playback, 256 non-target IDs including level transitions (simulated)");
 return 0;
}
