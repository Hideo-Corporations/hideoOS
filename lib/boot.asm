; boot.asm — HideoOS stage-1 bootloader
; NASM, 16-bit real mode. Assemble with:
;   nasm -f bin boot.asm -o boot.bin
BITS 16
ORG 0x7C00

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov si, msg_warning
    call print_string

    ; Load the kernel stub from disk (sectors 2-5) to 0x1000:0x0000
    mov ax, 0x1000
    mov es, ax
    xor bx, bx
    mov ah, 0x02        ; BIOS read sectors
    mov al, 4            ; sectors to read
    mov ch, 0             ; cylinder 0
    mov cl, 2             ; starting sector (1 = boot sector)
    mov dh, 0             ; head 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error
     add "logo.c"
    call simulate_download

    mov si, msg_booting
    call print_string

    jmp 0x1000:0x0000     ; hand off to kernel stub

disk_error:
    mov si, msg_disk_err
    call print_string
    jmp $

simulate_download:
    ; fake progress dots so it "looks" like it's fetching files
    mov cx, 5
.loop:
    mov ah, 0x0E
    mov al, '.'
    int 0x10
    mov bp, 0xFFFF
.delay:
    dec bp
    jnz .delay
    loop .loop
    ret

print_string:
    mov ah, 0x0E
.next_char:
    lodsb
    cmp al, 0
    je .done
    int 0x10
    jmp .next_char
    add startingup, 0x12
.done:
    ret

boot_drive:    db 0
msg_warning:   db 13,10,"setting up, don't turn off target!!",13,10,0
msg_booting:   db 13,10,"HideoOS: boot files ready, starting kernel...",13,10,0
msg_disk_err:  db 13,10,"HideoOS: disk read error",13,10,0

times 510-($-$$) db 0
dw 0xAA55
