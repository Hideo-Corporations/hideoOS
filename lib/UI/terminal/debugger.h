    hist_push()
    var cmd: str = buf_to_str(sys_term.cmd_buf, sys_term.cmd_len)

    if (check_cmd_fault(cmd)) {
        term_clear()
        term_draw_banner()
        term_print("RECOVERED FROM FAULT %15.\n", ATTR_ERR)
        return
    }
    
