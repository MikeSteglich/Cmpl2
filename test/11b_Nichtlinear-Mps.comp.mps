* CMPL - Free-MPS with nonlinear expressions - Export
NAME 11b_Nichtlinear-Mps
* OBJNAME f
OBJSENSE
    MIN
ROWS
 N f
 G c7
COLUMNS
 x c7 1
 y f 0
 GVANF 'MARKER' 'INTORG'
 i f 3
 i c7 1
 k f 0
 b f -1
 b c7 2
 GVEND 'MARKER' 'INTEND'
 __nlv[1] f 0
 __nlv[2] f 0
 __nlv[3] f 0
 __nlv[4] f 0
 __nlv[5] f 0
RHS
 RHS c7 1.5
BOUNDS
 LO BOUND x 0.1
 UP BOUND x 10
 LO BOUND y 0.1
 UP BOUND y 10
 LO BOUND i 0
 UP BOUND i 10
 LO BOUND k 1
 UP BOUND k 5
 LO BOUND b 0
 UP BOUND b 1
 FR BOUND __nlv[1]
 FR BOUND __nlv[2]
 LO BOUND __nlv[3] -1.5707963267948966
 UP BOUND __nlv[3] 1.5707963267948966
 LO BOUND __nlv[4] -1.5707963267948966
 UP BOUND __nlv[4] 1.5707963267948966
 LO BOUND __nlv[5] 0
 UP BOUND __nlv[5] 3.141592653589793
NLOBJ
    PLUS -1 -1
    EXP -1 0
    MULTIPLY -1 1
    CONSTANT 0.5 2
    VARIABLE x 2
    DIVIDE -1 0
    CONSTANT 1 5
    VARIABLE y 5
    DIVIDE -1 0
    PLUS -1 8
    MULTIPLY -1 9
    VARIABLE k 10
    VARIABLE k 10
    MULTIPLY -1 9
    CONSTANT -5 13
    VARIABLE k 13
    CONSTANT 6.25 9
    PLUS -1 8
    VARIABLE k 17
    CONSTANT 1 17
    CONSTANT 7 0
NLCONS
 c1 G 2
    MULTIPLY -1 -1
    POW -1 0
    VARIABLE x 1
    CONSTANT 0.5 1
    POW -1 0
    VARIABLE y 4
    CONSTANT 1.5 4
 c3 L 500
    PLUS -1 -1
    POW -1 0
    CONSTANT 2 1
    VARIABLE x 1
    EXP -1 0
    MULTIPLY -1 4
    VARIABLE y 5
    LOG -1 5
    VARIABLE x 7
 __nlc[1] E 0
    MINUS -1 -1
    VARIABLE __nlv[1] 0
    PLUS -1 0
    VARIABLE x 2
    MULTIPLY -1 2
    CONSTANT -1 4
    VARIABLE y 4
 c4 L 50
    PLUS -1 -1
    VARIABLE __nlv[2] 0
    MULTIPLY -1 0
    SIN -1 2
    VARIABLE x 3
    COS -1 2
    VARIABLE y 5
    TAN -1 0
    MULTIPLY -1 7
    CONSTANT 0.1 8
    VARIABLE x 8
    LOG10 -1 0
    VARIABLE y 11
    LOG2 -1 0
    PLUS -1 13
    VARIABLE x 14
    CONSTANT 1 14
 __nlc[3] E 0
    MINUS -1 -1
    SIN -1 0
    VARIABLE __nlv[3] 1
    DIVIDE -1 0
    VARIABLE y 3
    SQRT -1 3
    PLUS -1 5
    CONSTANT 1 6
    SQUARE -1 6
    VARIABLE y 8
 __nlc[4] E 0
    MINUS -1 -1
    SIN -1 0
    VARIABLE __nlv[4] 1
    MULTIPLY -1 0
    CONSTANT 0.1 3
    VARIABLE x 3
 __nlc[5] E 0
    MINUS -1 -1
    COS -1 0
    VARIABLE __nlv[5] 1
    MULTIPLY -1 0
    CONSTANT 0.1 3
    VARIABLE y 3
 c5 L 20
    PLUS -1 -1
    MULTIPLY -1 0
    CONSTANT 0.5 1
    MINUS -1 1
    EXP -1 3
    MULTIPLY -1 4
    CONSTANT 0.1 5
    VARIABLE x 5
    EXP -1 3
    UMINUS -1 8
    MULTIPLY -1 9
    CONSTANT 0.1 10
    VARIABLE x 10
    MULTIPLY -1 0
    CONSTANT 0.5 13
    PLUS -1 13
    EXP -1 15
    MULTIPLY -1 16
    CONSTANT 0.1 17
    VARIABLE y 17
    EXP -1 15
    UMINUS -1 20
    MULTIPLY -1 21
    CONSTANT 0.1 22
    VARIABLE y 22
    TANH -1 0
    VARIABLE x 25
    VARIABLE __nlv[3] 0
    VARIABLE __nlv[4] 0
    VARIABLE __nlv[5] 0
 c6 L 30.25
    PLUS -1 -1
    MULTIPLY -1 0
    CONSTANT 0.5 1
    MULTIPLY -1 1
    VARIABLE x 3
    VARIABLE y 3
    MULTIPLY -1 0
    CONSTANT 0.5 6
    VARIABLE x 6
    MULTIPLY -1 0
    CONSTANT 0.75 9
    VARIABLE y 9
 c2[1] G 1
    PLUS -1 -1
    LOG -1 0
    VARIABLE x 1
    MULTIPLY -1 0
    CONSTANT 2 3
    SQRT -1 3
    VARIABLE y 5
    MULTIPLY -1 0
    CONSTANT -0.25 7
    VARIABLE i 7
 c2[2] L 8
    PLUS -1 -1
    LOG -1 0
    VARIABLE x 1
    MULTIPLY -1 0
    CONSTANT 2 3
    SQRT -1 3
    VARIABLE y 5
    MULTIPLY -1 0
    CONSTANT -0.25 7
    VARIABLE i 7
GENCONS
 ABS __abs[__nlv[2]]
 __nlv[2]
 __nlv[1]
ENDATA
