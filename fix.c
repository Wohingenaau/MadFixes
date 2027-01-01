/* Mad Recomp: experimental Win32 Gassy Ball Fix. No CRT dependency.
   Windows API declarations use stdcall; source builds with GNU i386 tools. */
typedef unsigned char u8;
typedef unsigned int u32;
typedef int i32;
typedef void *handle;
#if defined(_MSC_VER)
#define WIN __stdcall
#elif defined(__i386__)
#define WIN __attribute__((stdcall))
#else
#define WIN /* host logic fixture only */
#endif
#define API(r,n,args) extern r WIN n args
API(handle,GetModuleHandleA,(const char*));
API(i32,GetModuleHandleExA,(u32,const char*,handle*));
API(u32,GetModuleFileNameA,(handle,char*,u32));
API(handle,CreateFileA,(const char*,u32,u32,handle,u32,u32,handle));
API(i32,ReadFile,(handle,void*,u32,u32*,handle));
API(i32,WriteFile,(handle,const void*,u32,u32*,handle));
API(i32,CloseHandle,(handle));
API(u32,GetFileSize,(handle,u32*));
API(i32,ReadProcessMemory,(handle,const void*,void*,u32,u32*));
API(handle,VirtualAlloc,(handle,u32,u32,u32));
API(i32,VirtualFree,(handle,u32,u32));
API(i32,VirtualProtect,(handle,u32,u32,u32*));
API(i32,FlushInstructionCache,(handle,const void*,u32));
API(u32,TlsAlloc,(void));
API(handle,TlsGetValue,(u32));
API(i32,TlsSetValue,(u32,handle));
API(i32,TlsFree,(u32));
API(u32,GetLastError,(void));
API(void,SetLastError,(u32));
API(i32,IsProcessorFeaturePresent,(u32));
API(void,OutputDebugStringA,(const char*));
API(i32,CryptAcquireContextA,(u32*,const char*,const char*,u32,u32));
API(i32,CryptCreateHash,(u32,u32,u32,u32,u32*));
API(i32,CryptHashData,(u32,const u8*,u32,u32));
API(i32,CryptGetHashParam,(u32,u32,u8*,u32*,u32));
API(i32,CryptDestroyHash,(u32));
API(i32,CryptReleaseContext,(u32,u32));

#define SELF ((handle)-1)
#define BAD_FILE ((handle)-1)
#define PREFERRED 0x400000u
#define EARLY 0x448943u
#define LATE 0x448b51u
#define LEVEL 0x606a38u
#define POOL 0x626560u
#define ACTOR_VTABLE 0x5cd728u
#define PROTO_VTABLE 0x5cdbbcu
static const u8 expected_hash[32] = {0xa8,0xdc,0xfe,0x45,0xda,0x2a,0x91,0x45,0x52,0x88,0x45,0xa8,0x63,0x10,0x16,0x11,0x07,0x48,0x96,0xf2,0x45,0x3a,0x4c,0xc1,0x6a,0x36,0x03,0x97,0xf7,0xec,0xda,0x28};
static const u8 player_guid[16] = {0xda,0xd9,0xc8,0x04,0x48,0x70,0x88,0x47,0x89,0x8e,0xca,0xc4,0x7f,0xab,0xac,0x3b};
static const u8 ball_guids[][16] = {
 {0xef,0x09,0x13,0x35,0xcf,0x91,0x1a,0x47,0x83,0xcd,0xfc,0x84,0x8e,0x72,0x0f,0x7f},
 {0x3e,0x7c,0xf9,0xa2,0x81,0xea,0xd5,0x43,0x87,0x9e,0xd2,0xb3,0x91,0xee,0x8b,0xff},
 {0x8b,0x81,0xf3,0xfe,0xcb,0x44,0x0e,0x46,0xbb,0x6f,0x0c,0x00,0xc6,0x6c,0xf1,0xa0},
 {0x9e,0xd9,0x54,0x9a,0x94,0x37,0x47,0x4b,0x88,0x62,0xe1,0xf4,0xf1,0xd6,0xe0,0xb4},
 {0x67,0x36,0x6c,0xe1,0xc2,0x21,0x95,0x41,0xb2,0x35,0xe6,0x78,0x42,0xc3,0x31,0xe9}
};
static u32 base, tls = 0xffffffffu;
static volatile i32 active, initialized, first_contact;
static char log_path[1024] = "GassyBallFix.log";
static u8 hash_buffer[8192];
/* Stubs jump through these pointers into copied original instructions. */
void *early_trampoline, *late_trampoline;
extern void early_stub(void), late_stub(void);

/* PUSHFD followed by PUSHAD: saved_esp is pre-PUSHAD ESP, one word
   below original ESP. The stubs restore all registers and FP/SIMD state. */
typedef struct {u32 edi,esi,ebp,saved_esp,ebx,edx,ecx,eax,eflags;} Registers;
static u32 va(u32 x) { return base + x - PREFERRED; }
static i32 equal(const void *p,const void *q,u32 n) {
 const u8 *a=p,*b=q; for(u32 i=0;i<n;i++) if(a[i]!=b[i]) return 0; return 1;
}
static void copy(void *p,const void *q,u32 n) {
 u8 *a=p;const u8 *b=q;for(u32 i=0;i<n;i++) a[i]=b[i];
}
static u32 len(const char *s) { u32 n=0;while(s[n])n++;return n; }
static u32 rd(const void *p) { const u8 *b=p;return (u32)b[0]|((u32)b[1]<<8)|((u32)b[2]<<16)|((u32)b[3]<<24); }
static void wr(void *p,u32 x) { u8 *b=p; for(u32 i=0;i<4;i++) b[i]=(u8)(x>>(i*8)); }
static i32 readmem(u32 p,void *out,u32 n) {
 u32 got=0; return p>=0x10000u && p+n>=p && ReadProcessMemory(SELF,(void*)p,out,n,&got) && got==n;
}
static i32 read32(u32 p,u32 *out) {return readmem(p,out,4);}
static i32 ptr_ok(u32 p){return p>=0x10000u && !(p&3);}
static void log_line(const char *s) {
 u32 count;
 handle f=CreateFileA(log_path,4,3,0,4,0x80,0); // FILE_APPEND_DATA / OPEN_ALWAYS
 if(f!=BAD_FILE){WriteFile(f,s,len(s),&count,0);WriteFile(f,"\r\n",2,&count,0);CloseHandle(f);}
 OutputDebugStringA(s);
}
static void fault(void) {if(__atomic_exchange_n(&active,0,__ATOMIC_SEQ_CST)) log_line("FAULT: unexpected role pairing; new swaps disabled. Restart the game.");}
static i32 fingerprint(const char *path) {
 handle f=CreateFileA(path,0x80000000u,1,0,3,0x80,0);
 if(f==BAD_FILE)return 0;
 u32 prov=0,hash=0,n=0,total=0,high=0,size=32;u8 digest[32];i32 ok=0;
 if(GetFileSize(f,&high)!=2342912u || high)goto end;
 if(!CryptAcquireContextA(&prov,0,0,24,0xf0000000u) || !CryptCreateHash(prov,0x800cu,0,0,&hash))goto end;
 do {
  if(!ReadFile(f,hash_buffer,sizeof(hash_buffer),&n,0))goto end;
  if(n && !CryptHashData(hash,hash_buffer,n,0))goto end;
  total+=n;
  if(total>2342912u)goto end;
 } while(n);
 ok=total==2342912u && CryptGetHashParam(hash,2,digest,&size,0) && size==32 && equal(digest,expected_hash,32);
end:
 if(hash)CryptDestroyHash(hash);
 if(prov)CryptReleaseContext(prov,0);
 CloseHandle(f);
 return ok;
}
/* Read only validated base-Actor and prototype structures. 1 = player,
   2 = known bowling ball. No raw runtime address is used as an actor ID. */
static i32 identity(u32 c,i32 player) {
 u32 a,p,b,v;u8 actor[0x2cc],proto[0x190];
 if(!ptr_ok(c)||!read32(c,&a)||!ptr_ok(a)||a+0x98!=c||
    !read32(a,&v)||v!=va(ACTOR_VTABLE))return 0;
 if(!readmem(a,actor,sizeof(actor)) || rd(actor)!=v || rd(actor+0x98)!=a ||
    rd(actor+0x1b0)!=(player?0xd25u:0x165u)||rd(actor+0x160)!=0x3f800000u)return 0;
 p=rd(actor+0x2c4);b=rd(actor+0x2c8);
 if(!ptr_ok(p)||!ptr_ok(b)||!readmem(p,proto,sizeof(proto))||
    rd(proto)!=va(PROTO_VTABLE)||rd(proto+0x18c)!=a||
    !read32(b+0x160,&v)||v!=a)return 0;
 if(player)return equal(proto+8,player_guid,16);
 for(u32 i=0;i<5;i++) if(equal(proto+8,ball_guids[i],16))return 1;
 return 0;
}
static i32 raw_matches(u32 frame,u32 node,u32 a,u32 b) {
 u32 off=node-va(POOL);u32 raw[3],saved[2];
 return a<b && off<12000u && off%12u==0 &&
   readmem(node,raw,sizeof(raw)) && raw[1]==a && raw[2]==b &&
   readmem(frame+0x18,saved,sizeof(saved)) && saved[0]==node && saved[1]==node;
}
static void before(Registers *r) {
 u32 frame=r->saved_esp+4, level,mode;
 if(!active)return;
 if(TlsGetValue(tls)) { fault(); return; }
 if(!read32(va(LEVEL),&level)||level!=3 || !read32(frame+0x58,&mode)||!(mode&255u))return;
 if(!identity(r->esi,1)||!identity(r->ebp,0)||!raw_matches(frame,r->ebx,r->esi,r->ebp))return;
 if(!TlsSetValue(tls,(handle)frame)){fault();return;}
 u32 a=r->esi; r->esi=r->ebp;r->ebp=a;
}
static void after(Registers *r) {
 u32 frame=r->saved_esp+4;
 /* The matching late hook also runs after a fault disabled new changes. */
 if((u32)TlsGetValue(tls)!=frame)return;
 i32 cleared=TlsSetValue(tls,0);
 if(!raw_matches(frame,r->ebx,r->ebp,r->esi)){fault();return;}
 u32 a=r->esi;r->esi=r->ebp;r->ebp=a;
 if(!cleared)fault();
 if(!__atomic_exchange_n(&first_contact,1,__ATOMIC_SEQ_CST))
  log_line("ACTIVE: first player-ball role swap completed.");
}
void before_hook(Registers *r){u32 e=GetLastError();before(r);SetLastError(e);}
void after_hook(Registers *r){u32 e=GetLastError();after(r);SetLastError(e);}
static i32 signature(u32 address,const u8 *s,u32 n){
 u8 bytes[16];return n<=16 && readmem(va(address),bytes,n) && equal(bytes,s,n);
}
static i32 guards(void) {
 static const u8 early[]={0x8d,0x44,0x24,0x20,0x50};
 static const u8 reload[]={0x8b,0x6b,0x04,0x8b,0x73,0x08};
 static const u8 late[]={0xd9,0x44,0x24,0x10,0xd8,0x1d};
 u32 x,e,nt[26];
 if(!read32(base,&x)||(x&65535u)!=0x5a4d||!read32(base+0x3c,&e)||e>4096||
    !readmem(base+e,nt,sizeof(nt))||nt[0]!=0x4550|| (nt[1]&65535u)!=0x14c||
    (nt[6]&65535u)!=0x10b || nt[20]!=0x258000)return 0;
 return signature(EARLY,early,sizeof(early))&&signature(0x448b4b,reload,sizeof(reload))&&
   signature(LATE,late,sizeof(late))&&read32(va(0x448b57),&x)&&x==va(0x5ca5a8)&&
   read32(va(ACTOR_VTABLE+0x84),&x)&&x==va(0x42d8f0)&&
   read32(va(ACTOR_VTABLE+0x88),&x)&&x==va(0x42d910);
}
static void jump(u8 *from,u32 to){from[0]=0xe9; wr(from+1,to-((u32)from+5));}
static i32 install(void) {
 u8 *p=(u8*)va(EARLY),*q=(u8*)va(LATE);u32 old,tmp;
 u8 *tr=VirtualAlloc(0,4096,0x3000,0x04); // RW while constructing trampolines
 if(!tr)return 0;
 copy(tr,p,5);jump(tr+5,(u32)p+5);
 copy(tr+16,q,10);jump(tr+26,(u32)q+10);
 if(!VirtualProtect(tr,4096,0x20,&old)||!FlushInstructionCache(SELF,tr,4096)){VirtualFree(tr,0,0x8000);return 0;}
 early_trampoline=tr;late_trampoline=tr+16;
 // Two sites are on the same page. This only runs during startup, before
 // any level is loaded, on the ASI loader's synchronous initialization path.
 if(!VirtualProtect(p,((u32)q+10)-(u32)p,0x40,&old)) {VirtualFree(tr,0,0x8000);return 0;}
 if(!guards()){
  VirtualProtect(p,((u32)q+10)-(u32)p,old,&tmp);VirtualFree(tr,0,0x8000);return 0;
 }
 jump(q,(u32)late_stub);for(u32 i=5;i<10;i++)q[i]=0x90;
 jump(p,(u32)early_stub);
 if(!FlushInstructionCache(SELF,p,((u32)q+10)-(u32)p)) {
  copy(p,tr,5);copy(q,tr+16,10);FlushInstructionCache(SELF,p,((u32)q+10)-(u32)p);
  VirtualProtect(p,((u32)q+10)-(u32)p,old,&tmp);return 0;
 }
 if(!VirtualProtect(p,((u32)q+10)-(u32)p,old,&tmp)) {
  log_line("FAULT: page protection restoration failed. Hooks inactive; exit game.");return 0;
 }
 return 1;
}
void InitializeASI(void) {
 char path[1024];u32 n,i,level;handle pinned;
 if(__atomic_exchange_n(&initialized,1,__ATOMIC_SEQ_CST))return;
 base=(u32)GetModuleHandleA(0);n=GetModuleFileNameA((handle)base,path,sizeof(path));
 if(!base||!n||n>=sizeof(path))return;
 i=n;while(i && path[i-1]!='\\' && path[i-1]!='/')i--;
 if(i+sizeof("GassyBallFix.log")>sizeof(log_path))return;
 copy(log_path,path,i);copy(log_path+i,"GassyBallFix.log",sizeof("GassyBallFix.log"));
 log_line("Mad Recomp Gassy Ball Fix v0.1 experimental startup");
 if(!fingerprint(path)||!guards()){log_line("REFUSED: unsupported Game.exe or conflicting hooks.");return;}
 if(!read32(va(LEVEL),&level)||level!=0xffffffffu){log_line("REFUSED: game has already started a level; load only at startup.");return;}
 if(!IsProcessorFeaturePresent(6)){log_line("REFUSED: SSE/FXSAVE support required.");return;}
 tls=TlsAlloc();if(tls==0xffffffffu){log_line("REFUSED: TLS allocation failed.");return;}
 // Keep code resident while the game can execute installed branches.
 if(!GetModuleHandleExA(5,(const char*)InitializeASI,&pinned)){TlsFree(tls);log_line("REFUSED: module pin failed.");return;}
 if(!install()){log_line("REFUSED: hook installation failed.");return;}
 active=1; log_line("READY: both hooks installed; fix enabled for verified Penguin Mutiny player-ball pairs.");
}
/* No loader-lock operations. Requires Ultimate ASI Loader InitializeASI. */
i32 WIN DllEntry(handle module,u32 reason,handle reserved) {
 (void)module;(void)reason;(void)reserved;return 1;
}
