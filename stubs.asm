.686p
.xmm
.model flat
option casemap:none
.code
hook macro stub,callback,tramp
 local original
 extern callback:proc
 extern tramp:dword
 public stub
 stub proc
 pushfd
 cmp dword ptr ds:[00606a38h],3
 jne original
 pushad
 mov ebx,esp
 sub esp,528
 and esp,-16
 fxsave [esp]
 cld
 sub esp,12
 push ebx
 call callback
 add esp,16
 fxrstor [esp]
 mov esp,ebx
 popad
 original:
 popfd
 jmp dword ptr [tramp]
 stub endp
endm
hook _early_stub,_before_hook,_early_trampoline
hook _late_stub,_after_hook,_late_trampoline
end
