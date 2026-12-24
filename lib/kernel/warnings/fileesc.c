// Example check when stepping into a directory or buffering entries:
uint32_t dir_cache_cost = sizeof(HideoFileEntry) * MAX_ENTRIES; // ~4.3 KB per directory

if (!selector_try_allocate_session(dir_cache_cost)) {
    // Warning was displayed on screen; revert directory change and stay put
    continue;
}
