#include <assert.h>
#include <stdio.h>
#include "balls.c"
static u8 actors[2][0x400],proto[2][0x200],body[2][0x200];
static u32 ac,bc,earlyA,earlyB,lateA,lateB,pool_addr;
u32 mock_level_address;
static void actor(int i,u32 flags,const u8 *guid){
 u8 *a=actors[i],*p=proto[i],*b=body[i];
 wr(a,va(ACTOR_VTABLE));wr(a+0x98,(u32)a);wr(a+0x160,0x3f800000);
 wr(a+0x1b0,flags);wr(a+0x2c4,(u32)p);wr(a+0x2c8,(u32)b);
 wr(p,va(PROTO_VTABLE));copy(p+8,guid,16);wr(p+0x18c,(u32)a);wr(b+0x160,(u32)a);
}
__declspec(naked) static void back(void){__asm ret}
#pragma warning(suppress:4100) // naked entry reads mode at ESP+4
__declspec(naked) static void runPair(u32 mode){
 __asm {
  mov eax,[esp+4]
  pushad
  mov esi,ac
  mov ebx,pool_addr
  sub esp,100h
  mov [esp+14h],ebx
  mov [esp+18h],ebx
  mov [esp+54h],eax
  mov ebp,bc
  call early_stub
  mov earlyA,esi
  mov earlyB,ebp
  call late_stub
  mov lateA,esi
  mov lateB,ebp
  add esp,100h
  popad
  ret
 }
}
static void contact(u32 mode,int swap){
 SetLastError(137);
 runPair(mode);
 assert(GetLastError()==137);
 assert(earlyA==(swap?bc:ac)&&earlyB==(swap?ac:bc));
 assert(lateA==ac&&lateB==bc&&!TlsGetValue(tls));
 assert(rd((void*)(pool_addr+4))==ac&&rd((void*)(pool_addr+8))==bc);
}
int main(void){
 /* Allocate the synthetic game data anywhere permitted by Windows ASLR.
    Only the test stub reads the relocated level; native stubs are unchanged. */
 void *arena=VirtualAlloc(0,0x30000,0x3000,4);
 assert(arena);
 base=(u32)arena-(0x600000u-PREFERRED);
 pool_addr=va(POOL);mock_level_address=va(LEVEL);
 tls=TlsAlloc();assert(tls!=0xffffffff);active=1;
 early_trampoline=late_trampoline=(void*)back;
 ac=(u32)actors[0]+0x98;bc=(u32)actors[1]+0x98;
 wr((void*)(pool_addr+4),ac);wr((void*)(pool_addr+8),bc);
 actor(0,0xd25,player_guid);
 for(int i=0;i<5;i++){
  actor(1,0x165,ball_guids[i]);
  for(int j=-1;j<256;j++){
   wr((void*)mock_level_address,(u32)j);
   contact(1,j==3);
  }
  wr((void*)mock_level_address,3);contact(0,0);
  proto[1][8]^=1;contact(1,0);proto[1][8]^=1;
  wr(actors[1]+0x1b0,0x365);contact(1,0);
 }
 assert(active&&first_contact);
 TlsFree(tls);
 assert(VirtualFree(arena,0,0x8000));
 puts("PASS both ball stubs, 5 balls x 257 level IDs, invalid flags, GUID, mode, TLS, LastError, raw pair");
 return 0;
}
