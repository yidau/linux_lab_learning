set pagination off
set disassembly-flavor intel
set disable-randomization off
tbreak *recover
run
printf "\n--- callback entry ---\n"
x/i $pc
info registers rdi rsp rip
set $incoming = $rdi
bt
set $base = (void *)&items[0]
set $link = (void *)&items[0].link
p/x $base
p/x $link
p (void *)$incoming == $link
x/4bx &items[0].id
disassemble /r recover
finish
printf "\n--- back in dispatch ---\n"
p/x $rax
p (void *)$rax == $base
continue
