CC ?= cc
CFLAGS += -O2 -Wall -Wextra
PKGS = x11 xft imlib2 xinerama
lock: lock.c
	$(CC) $(CFLAGS) -o $@ lock.c $$(pkg-config --cflags --libs $(PKGS)) -lpam -lm
clean:
	rm -f lock
