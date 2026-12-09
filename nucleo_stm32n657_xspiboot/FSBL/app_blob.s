/*
 * Application incluse dans l'image du FSBL (cf. FSBL/fsbl.c).
 * "Project.bin" est cherché dans les répertoires -I (le Makefile passe
 * -I$(BUILD_DIR)). Section en .rodata pour être placée par fsbl.ld et
 * conservée malgré --gc-sections (KEEP via symbole référencé).
 */
  .section .rodata.app_blob, "a", %progbits
  .balign 4
  .global app_blob_start
  .global app_blob_end
app_blob_start:
  .incbin "Project.bin"
app_blob_end:
  .balign 4
