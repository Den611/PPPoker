CC = gcc
LIBS = -lm


all: bot.out run clean

run: bot.out
	@./bot.out

bot.out: bot_monte_karlo.c
	@$(CC) bot_monte_karlo.c -o $@ $(LIBS)

clean:
	@rm -f *.o
	@rm -f *.out

