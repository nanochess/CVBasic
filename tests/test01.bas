	'
	' CVBasic test of deep EXIT
	'
	' by Oscar Toledo G.
	' https://nanochess.org/
	'
	' Creation date: Dec/15/2026.
	'
	
	PRINT AT 545,"Hello"

	FOR A = 1 TO 6
		B = 1
		WHILE B < 6
			PRINT AT A * 32 + B + 4, "*"
			IF A = 4 AND B = 3 THEN EXIT FOR
			B = B + 1
		WEND
	NEXT A

	FOR A = 1 TO 6
		B = 1
		WHILE B < 6
			PRINT AT A * 32 + B + 16, "+"
			SELECT CASE B
				CASE 3
					IF A = 4 THEN EXIT WHILE
			END SELECT
			B = B + 1
		WEND
	NEXT A


	PRINT AT 551,"World!"
	WHILE 1: WEND

