; vmd_backdoor_x64.asm — MSVC x64 için derleyicisiz komutlar (MASM).
; 1) VMware VMXh backdoor probu: EAX='VMXh' (0x564D5868), ECX=10 (GET_VERSION),
;    port 0x5658. VMware altında IN sonrası EBX='VMXh' döner; diğer ortamlarda
;    #GP fırlatır (çağıran tarafta __except ile yakalanır — family_d2sysinfo.cpp).
; 2) Deskriptör okumaları (family_descriptor.cpp): SIDT/SGDT 10 bayt yazar;
;    SLDT/STR seçici döndürür. (MSVC x64 satıriçi asm desteklemez → MASM.)

.code
; ------------------------------------------------------------------ backdoor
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

; ------------------------------------------------------------------ deskriptörler
; (rcx) = 10 baytlık ham tampona SIDT/SGDT yazar
vmd_sidt proc
    sidt [rcx]
    ret
vmd_sidt endp

vmd_sgdt proc
    sgdt [rcx]
    ret
vmd_sgdt endp

vmd_sldt proc
    xor eax, eax
    sldt ax
    ret                     ; rax = LDT seçici
vmd_sldt endp

vmd_str_sel proc
    xor eax, eax
    str  ax
    ret                     ; rax = TR seçici
vmd_str_sel endp

end
