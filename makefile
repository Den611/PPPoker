CC = gcc
LIBS = -lm
COMP = -c


all: run clean

run: main.out
	@./main.out


main.out: emulate.o bot.o bot_monte_karlo.o
	@$(CC) emulate.o bot.o bot_monte_karlo.o -o $@ $(LIBS)


emulate.o: emulate.c
	@$(CC) $(COMP) emulate.c -o $@ $(LIBS)
	@echo "Compilate emul_main finish successfully."


bot.o: bot.c bot_monte_karlo.c
	@$(CC) $(COMP) bot.c -o $@ $(LIBS)
	@echo "Compilate bot finish successfully."

bot_monte_karlo.o: bot_monte_karlo.c
	@$(CC) $(COMP) bot_monte_karlo.c -o $@ $(LIBS)
	@echo "Compilate bot_monte_karlo finish successfully."

clean:
	@rm -f *.o
	@rm -f *.out

