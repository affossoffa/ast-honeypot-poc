	INT	0,52
	INT	0,4
	SUP	0,main
	RET	0,0
get_status:
	INT	0,16
	LDA	1,-4
	LOD	1,12
	LITI	0,100
	ADDI	0,0
	STO	0,0
	RET	0,0
	RET	0,0
mock_status:
	INT	0,16
	INT	0,12
	LDA	0,12
	LOD	1,12
	POP	0,5
	ADDR	0,printf
	CAL	0,0
	LDA	1,-4
	LITI	0,0
	STO	0,0
	RET	0,0
	RET	0,0
main:
	INT	0,12
	INT	0,12
	LDA	0,36
	INT	0,16
	LITI	0,10
	POP	0,4
	ADDR	0,mock_status
	CAL	0,0
	POP	0,5
	ADDR	0,printf
	CAL	0,0
	LDA	1,-4
	LITI	0,0
	STO	0,0
	RET	0,0
	RET	0,0
.literal    12 "[LOG] Request: %d\n"
.literal    36 "Result: %d\n"
