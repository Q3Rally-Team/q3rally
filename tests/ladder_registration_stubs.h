/* The match and ghost harnesses do not exercise registration or config writes. */
qboolean Sys_RandomBytes( byte *buffer, int length ) {
    (void) buffer;
    (void) length;
    return qfalse;
}

void Com_WriteConfiguration( void ) {
}
