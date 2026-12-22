; kernel_entry.asm — HideoOS stage-2 entry point
; Loaded by boot.asm at 0x1000:0x0000. Sets up segments/stack,
; then calls the freestanding C kernel (kmain).
BITS 16
ORG 0x0000

kernel_entry:
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0xFFF0

    extern kmain
    call kmain

    cli
.hang:
    hlt
    jmp .hang
    
