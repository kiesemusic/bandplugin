    .section .rodata
    .global ba_ui_zip
    .global ba_ui_zip_ende
    .balign 16
ba_ui_zip:
    .incbin BA_UI_ZIP
ba_ui_zip_ende:
    .byte 0
    .section .note.GNU-stack,"",%progbits
