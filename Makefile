CC = arm-linux-gnueabihf-gcc
App/PocketStudio/pocketstudio_libretro.so: core.c
	$(CC) -std=c99 -O2 -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard -fPIC -shared -o $@ $<
