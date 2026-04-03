; =============================================================================
; ISR / IRQ stubs
;
; Stack layout when common stub is reached (low → high address):
;   int_no  err_code  eip  cs  eflags  [useresp  ss]
; After pusha + push ds (low → high):
;   ds  edi esi ebp esp ebx edx ecx eax  int_no  err_code  eip cs eflags ...
;
; This exactly matches registers_t in isr.h.
; =============================================================================

; ── Macros ───────────────────────────────────────────────────────────────────

; Exception WITHOUT a CPU-generated error code — push a dummy 0 for err_code.
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    cli
    push dword 0        ; dummy err_code (higher addr)
    push dword %1       ; int_no         (lower  addr)
    jmp  isr_common_stub
%endmacro

; Exception WITH a CPU-generated error code already on the stack.
%macro ISR_ERRCODE 1
global isr%1
isr%1:
    cli
    push dword %1       ; int_no (err_code already pushed by CPU above it)
    jmp  isr_common_stub
%endmacro

; Hardware IRQ — maps physical IRQ N to vector (32+N).
%macro IRQ 2
global irq%1
irq%1:
    cli
    push dword 0        ; dummy err_code
    push dword %2       ; vector number
    jmp  irq_common_stub
%endmacro

; ── Exception stubs (vectors 0–31) ───────────────────────────────────────────
ISR_NOERRCODE  0    ; #DE  Division Error
ISR_NOERRCODE  1    ; #DB  Debug
ISR_NOERRCODE  2    ;      NMI
ISR_NOERRCODE  3    ; #BP  Breakpoint
ISR_NOERRCODE  4    ; #OF  Overflow
ISR_NOERRCODE  5    ; #BR  Bound Range Exceeded
ISR_NOERRCODE  6    ; #UD  Invalid Opcode
ISR_NOERRCODE  7    ; #NM  Device Not Available
ISR_ERRCODE    8    ; #DF  Double Fault         (error code = 0)
ISR_NOERRCODE  9    ;      Coprocessor Segment Overrun
ISR_ERRCODE   10    ; #TS  Invalid TSS
ISR_ERRCODE   11    ; #NP  Segment Not Present
ISR_ERRCODE   12    ; #SS  Stack-Segment Fault
ISR_ERRCODE   13    ; #GP  General Protection Fault
ISR_ERRCODE   14    ; #PF  Page Fault
ISR_NOERRCODE 15    ;      Reserved
ISR_NOERRCODE 16    ; #MF  x87 FP Exception
ISR_ERRCODE   17    ; #AC  Alignment Check
ISR_NOERRCODE 18    ; #MC  Machine Check
ISR_NOERRCODE 19    ; #XM  SIMD FP Exception
ISR_NOERRCODE 20    ; #VE  Virtualization Exception
ISR_NOERRCODE 21
ISR_NOERRCODE 22
ISR_NOERRCODE 23
ISR_NOERRCODE 24
ISR_NOERRCODE 25
ISR_NOERRCODE 26
ISR_NOERRCODE 27
ISR_NOERRCODE 28
ISR_NOERRCODE 29
ISR_ERRCODE   30    ; #SX  Security Exception
ISR_NOERRCODE 31

; ── IRQ stubs (vectors 32–47) ────────────────────────────────────────────────
IRQ  0, 32   ; PIT timer
IRQ  1, 33   ; PS/2 keyboard
IRQ  2, 34   ; cascade
IRQ  3, 35   ; COM2
IRQ  4, 36   ; COM1
IRQ  5, 37   ; LPT2
IRQ  6, 38   ; floppy
IRQ  7, 39   ; LPT1
IRQ  8, 40   ; RTC
IRQ  9, 41
IRQ 10, 42
IRQ 11, 43
IRQ 12, 44   ; PS/2 mouse
IRQ 13, 45   ; FPU
IRQ 14, 46   ; ATA primary
IRQ 15, 47   ; ATA secondary

; ── Common ISR stub (exceptions) ─────────────────────────────────────────────
extern isr_handler

isr_common_stub:
    pusha               ; saves eax ecx edx ebx esp ebp esi edi

    mov  ax, ds
    push eax            ; save data segment

    mov  ax, 0x10       ; load kernel data segment
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax

    push esp            ; pass pointer to registers_t as argument
    call isr_handler
    add  esp, 4

    pop  eax            ; restore original data segment
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax

    popa
    add  esp, 8         ; discard int_no and err_code
    iret

; ── Common IRQ stub (hardware interrupts) ────────────────────────────────────
extern irq_handler

irq_common_stub:
    pusha

    mov  ax, ds
    push eax

    mov  ax, 0x10
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax

    push esp
    call irq_handler
    add  esp, 4

    pop  eax
    mov  ds, ax
    mov  es, ax
    mov  fs, ax
    mov  gs, ax

    popa
    add  esp, 8
    iret
