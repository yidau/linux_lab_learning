set pagination off
set disable-randomization off
catch syscall write
run
printf "\n--- write: entry ---\n"
bt
info registers orig_rax rdi rsi rdx
x/s $rsi
x/i $pc-2
continue
printf "\n--- write: return ---\n"
p/d (long)$rax
disable
continue
