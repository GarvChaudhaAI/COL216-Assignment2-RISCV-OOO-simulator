.A: 1 2 3 4 

loop:
    addi x2, x1, 1
    beq x1, x2, loop
    lw x3, .A(2)
    jne x1,x2,loop
    