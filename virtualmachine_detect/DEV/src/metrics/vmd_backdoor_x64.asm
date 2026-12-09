; vmd_backdoor_x64.asm — VMware VMXh backdoor probu (MASM x64, MSVC CI hedefi)
; Ken Kato backdoor: EAX='VMXh' (0x564D5868), ECX=10 (GET_VERSION), port 0x5658.
; VMware altında IN sonrası EBX='VMXh' döner; diğer ortamlarda #GP fırlatır
; (çağıran tarafta __except ile yakalanır — family_d2sysinfo.cpp).
; Dönüş: RAX = EBX değeri.
.code
vmd_vmxh_probe proc
    push rbx
    sub  rsp, 28h            ; shadow space + hizalama
    mov  rax, 564D5868h      ; 'VMXh'
    mov  rcx, 0Ah            ; CMD_GETVERSION
    mov  dx, 5658h           ; VMware backdoor portu
    in   eax, dx
    mov  rax, rbx            ; EBX = 'VMXh' ise VMware
    add  rsp, 28h
    pop  rbx
    ret
vmd_vmxh_probe endp
end
