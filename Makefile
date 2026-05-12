default: 
	gcc ./assets/main.c -Llib -Iinclude -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o ./out/game
	./out/game
