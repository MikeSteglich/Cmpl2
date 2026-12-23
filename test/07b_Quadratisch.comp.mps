* CMPL - Free-MPS - Export
NAME 07b_Quadratisch
* OBJNAME f
* OBJSENSE MIN
ROWS
 N f
 L c1
 L c2
 L c3
 G c4
COLUMNS
 x f -4 c3 3
 x c4 1
 y c4 1
 GVANF 'MARKER' 'INTORG'
 i c4 1
 z f 0
 GVEND 'MARKER' 'INTEND'
RHS
 RHS c1 8 c2 12
 RHS c3 100 c4 1
BOUNDS
 UP BOUND x 10.000000
 UP BOUND y 10.000000
 UP BOUND i 10
 UP BOUND z 10
QMATRIX
 x x 1.000000
 x y 1
 y x 1
 y y 3.000000
 i i 2
QCMATRIX c1
 x x 1
 y y 1
QCMATRIX c2
 i i 1
 i z 1
 z i 1
 z z 1
QCMATRIX c3
 x x 0.500000
 x y 0.500000
 y x 0.500000
ENDATA
