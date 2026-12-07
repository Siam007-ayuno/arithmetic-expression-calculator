calculator_fb: calculator.y calculator.l
	bison -d calculator.y
	flex calculator.l
	gcc calculator.tab.c lex.yy.c -o calculator_fb

clean:
	rm -f calculator_fb calculator.tab.c calculator.tab.h lex.yy.c
