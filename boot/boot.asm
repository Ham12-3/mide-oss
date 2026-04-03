; =============================================================================
; NovOS Bootloader - Multiboot-compliant entry point
; =============================================================================

; Multiboot constants
MBALIGN     equ  1 << 0            ; Align loaded modules on page boundaries
MEMINFO     equ  1 << 1            ; Provide memory map
FLAGS       equ  MBALIGN | MEMINFO
MAGIC       equ  0x1BADB002        ; Magic number for bootloader
CHECKSUM    equ -(MAGIC + FLAGS)   ; Checksum to prove we are multiboot

; =============================================================================
; Multiboot header - must be in the first 8KB of the kernel image
; =============================================================================
section .multiboot
align 4
    dd MAGIC
    dd FLAGS
    dd CHECKSUM

; =============================================================================
; BSS: Kernel stack
; =============================================================================
section .bss
align 16
stack_bottom:
    resb 16384              ; 16 KiB stack
stack_top:

; =============================================================================
; Text: Kernel entry point
; =============================================================================
section .text
global _start:function (_start.end - _start)

_start:
    ; Set up the stack pointer
    mov esp, stack_top

    ; Push multiboot info for kernel_main(uint32_t magic, multiboot_info_t *mbi)
    ; cdecl: push right-to-left, so push mbi first, then magic
    push ebx                ; multiboot info struct pointer (mbi)
    push eax                ; multiboot magic number

    ; Call the C kernel entry point
    extern kernel_main
    call kernel_main

    ; If kernel_main ever returns, hang the CPU
    cli
.hang:
    hlt
    jmp .hang
.end:
