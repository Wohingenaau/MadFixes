.686p
.xmm
.model flat
option casemap:none
.code
IFDEF MOCK_LEVEL
 extern _mock_level_address:dword
ENDIF
hook macro stub,callback,tramp
 local original
 extern callback:proc
 extern tramp:dword
 public stub
 stub proc
 pushfd
 IFDEF MOCK_LEVEL
  push eax
  mov eax,dword ptr [_mock_level_address]
  cmp dword ptr [eax],3
  pop eax
 ELSE
  cmp dword ptr ds:[00606a38h],3
 ENDIF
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
