target remote :1234
set architecture riscv:rv32
layout split
break main
break trap_handler
break schedule
continue
