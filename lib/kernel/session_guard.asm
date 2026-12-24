; session_guard.asm
; 32-bit x86 NASM guard for hideoOS File Selector background session (256 KB limit)

[BITS 32]

section .data
    ; 256 KB = 256 * 1024 = 262,144 bytes (0x40000)
    SESSION_LIMIT_BYTES equ 262144

section .text
    global check_selector_session_quota
    extern trigger_storage_low_warning

; bool check_selector_session_quota(uint32_t current_session_bytes)
check_selector_session_quota:
    push ebp
    mov ebp, esp

    mov eax, [ebp + 8]              ; Load current_session_bytes argument into EAX
    cmp eax, SESSION_LIMIT_BYTES    ; Compare against 256 KB (0x40000)
    jbe .within_quota               ; Jump if <= 256 KB (unsigned)

.quota_exceeded:
    call trigger_storage_low_warning ; Render VGA warning modal & wait for ack
    mov eax, 1                      ; Return true (1 = limit exceeded / blocked)
    jmp .done

.within_quota:
    xor eax, eax                    ; Return false (0 = safe to continue)

.done:
    pop ebp
    ret
    
