; =============================================================================
; GDT flush — load the new GDT and reload all segment registers
; Called from C as: void gdt_flush(uint32_t gdt_ptr_addr);
; =============================================================================

global gdt_flush

gdt_flush:
    mov eax, [esp+4]    ; fetch the pointer to our gdt_ptr_t struct
    lgdt [eax]          ; load the GDT

    ; Reload data segment registers with the data-segment selector (index 2 → offset 0x10)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Far jump to reload CS with the code-segment selector (index 1 → offset 0x08)
    jmp 0x08:.flush
.flush:
    ret
